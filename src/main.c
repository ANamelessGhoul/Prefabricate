
#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <stdio.h>
#include <sys/types.h>
#include "stringlib.h"
#include "resizable_array.h"

// #define ONLY_TESTS

typedef struct PageElement
{
    int type;
    int level;
    String content;
} PageElement;

typedef struct PageElementArray
{
    RA_MEMBERS(PageElement)
} PageElementArray;

enum PageElementType
{
    PE_TEXT,
    PE_META,
    PE_PARAGRAPH_BEGIN,
    PE_PARAGRAPH_END,
    PE_HEADING,
    PE_HEADING_END,
    PE_BOLD,
    PE_ITALIC,
    PE_LINK,
    PE_LINK_END,
    PE_IMAGE,
    PE_IMAGE_END,
    _PE_COUNT
};

const char* ElementTypeNames[_PE_COUNT] = {
    "TEXT",
    "META",
    "PARAGRAPH_BEGIN",
    "PARAGRAPH_END",
    "HEADING",
    "HEADING_END",
    "BOLD",
    "ITALIC",
    "LINK",
    "LINK_END",
    "IMAGE",
    "IMAGE_END",
};


enum VariantType 
{
    VAR_NIL,
    VAR_STRING,
    VAR_INTEGER,
    VAR_FLOATING,
    VAR_BOOLEAN,
    VAR_ARRAY,
    VAR_DICTIONARY,
    _VAR_COUNT,
};

const char* VariantNames[_VAR_COUNT] = {
    "NIL",
    "STRING",
    "INTEGER",
    "FLOATING",
    "BOOLEAN",
    "ARRAY",
    "DICTIONARY",
};

typedef struct Variant Variant;

typedef struct Array 
{
    RA_MEMBERS(Variant)
} Array;

typedef struct StringArray
{
    RA_MEMBERS(String)
} StringArray;


typedef struct Dictionary
{
    StringArray keys;
    Array values;
} Dictionary;

struct Variant
{
    int type;
    union {
        String string;
        int integer;
        float floating;
        bool boolean;
        Array array;
        Dictionary dictionary;
    } as;
};


typedef struct DictionaryArray
{
    RA_MEMBERS(Dictionary)
} DictionaryArray;

typedef struct Page
{
    String source_path;
    String file;
    String content_window;
    String processed_content;
    Dictionary metadata;
} Page;

struct 
{
    Dictionary config;
    Dictionary* current_metadata;

    String templates_folder;
    String includes_folder;
    String pages_folder;
    String output_folder;
} STATE;


Page PageLoad(String path);
void PageProcess(Page* page);
void PageExport(Page* page); // TODO: Return success, and take page by value once we have stacked metadata
void PageFree(Page* page);

String LoadEntireFile(const char* filepath);
void WriteFile(const char* filepath, String text);

String ExpandTemplate(const char* filepath);
String ExpandTemplateStr(String template);
Dictionary LoadConfig(const char* filepath);
Variant GetConfig(String key);
String GetConfigString(String key);

PageElementArray ParseMarkdown(String markdown);
String PageToHtml(PageElementArray markdown);
Dictionary ParseMetadata(String text, size_t* metadata_end);
Dictionary ParseConfig(String text);
Variant ParseVariant(String text);
Variant ParseVariantIterative(String* text);

Dictionary DictionaryCopy(Dictionary dict);
void DictionaryFree(Dictionary* dict);
bool DictionaryHasKey(Dictionary dict, String key);
Variant DictionaryGet(Dictionary dict, String key);
void DictionarySet(Dictionary* dict, String key, Variant value);

Array ArrayCopy(Array array);
void ArrayFree(Array* array);
void ArrayPush(Array* array, Variant variant);

void VarPrint(Variant var);

#define VarMake(x) _Generic((x), char*: VarCStr, String: VarStr, int: VarInt, double: VarFloat, float: VarFloat, bool: VarBool, Variant: VarCopy)(x)
#define VarTrue ((Variant){ .type=VAR_BOOLEAN, .as.boolean=true })
#define VarFalse ((Variant){ .type=VAR_BOOLEAN, .as.boolean=false })

Variant VarNil();
Variant VarStr(String value); // NOTE: A copy of the string will be created
Variant VarCStr(const char* value); // NOTE: A copy of the string will be created
Variant VarInt(int value);
Variant VarFloat(float value);
Variant VarBool(bool value);
Variant VarArray(Array array); // NOTE: A copy of the array and all of it's contents will be created
Variant VarDictionary(Dictionary dictionary); // NOTE: A copy of the dictionary and all of it's contents will be created
Variant VarCopy(Variant value);
void VarFree(Variant* var);

bool VarEqual(Variant lhs, Variant rhs);

String* VarAsString(Variant* var);
int* VarAsInteger(Variant* var);
float* VarAsFloat(Variant* var);
bool* VarAsBool(Variant* var);
Array* VarAsArray(Variant* var);
Dictionary* VarAsDictionary(Variant* var);

String VarToString(Variant var);
void VarToStringInPlace(Variant var, String* string);
int VarToInteger(Variant var);
float VarToFloat(Variant var);
bool VarToBool(Variant var);


String TrimSpaces(String string);
String TrimSpacesBegin(String string);
String TrimSpacesEnd(String string);

bool MakeDirectory(String dir);
bool MakeDirectoryRecursive(String dir);
void ScanDirectoryFiles(String basePath, StringArray *files, bool scanSubdirs);
bool ChangeDirectory(const char *dirPath);
bool CopyDirectory(const char* source, const char* dest);


#define TEST_CASE(input, output) do { Variant result = ParseVariant(StrLit(input)); Variant truth = VarMake(output); if (VarEqual(result, truth)) { printf("SUCCESS:\n"); } else { printf("X FAILURE:\n"); } VarPrint(result); VarFree(&result); VarFree(&truth); } while(0)


int main(int argc, char** argv)
{
    if (argc > 1)
    {
        const char* path = argv[1];
        if (!ChangeDirectory(path))
        {
            printf("ERROR: Could not use directory \"%s\"\n", path);
            return 1;
        }
    }


#ifdef ONLY_TESTS
    {
        TEST_CASE("\"This is a string with a quotaition(\\\") and a tab(\\t)\"", "This is a string with a quotaition(\") and a tab(\t)");
        TEST_CASE("\"This is a simpler string.\"", "This is a simpler string.");
        TEST_CASE("true", VarTrue);
        TEST_CASE("false", VarFalse);
        TEST_CASE("8192307", 8192307);
        TEST_CASE("0", 0);
        TEST_CASE("-43242", -43242);
        TEST_CASE("0x8192307", 0x8192307);
        TEST_CASE("04122307", 04122307);
        TEST_CASE("0b110011", 51);
        TEST_CASE("0.0", 0.f);
        TEST_CASE("8914.28749", 8914.28749f);
        TEST_CASE("-8914.28749", -8914.28749f);
        
        TEST_CASE("0", VarFalse);
        TEST_CASE("0.0", VarFalse);

        String str = {0};

        str = VarToString(VarMake(100));
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);

        str = VarToString(VarMake(100.0193f));
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);

        str = VarToString(VarTrue);
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);

        str = VarToString(VarFalse);
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);

        Variant var = VarCStr("Hello World!");
        str = VarToString(var);
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);
        VarFree(&var);



        Dictionary config = ParseConfig(StrLit(
            "key1: \"value\"\n"
            "key2: 1\n"
            "key3: 12.3\n"
            "key4: true\n"
            "key5: false\n"
            "key6: \"something or other\""));

        Variant config_var = VarDictionary(config);
        String config_str = VarToString(config_var);
        printf(STR_PRI"\n", STR_EXPAND(config_str));
        VarFree(&config_var);
        StrFree(&config_str);


        for (int i = 0; i < config.keys.count; i++)
        {
            printf(STR_PRI":\n", STR_EXPAND(config.keys.items[i]));
            VarPrint(config.values.items[i]);
        }

        DictionaryFree(&config);

        config = LoadConfig("./site.cfg");

        for (int i = 0; i < config.keys.count; i++)
        {
            printf(STR_PRI":\n", STR_EXPAND(config.keys.items[i]));
            VarPrint(config.values.items[i]);
        }
        DictionaryFree(&config);

        Variant array = ParseVariant(StrLit("[\"Item 1\", [2], [3.0, [true], []], false, nil, 1]"));
        VarPrint(array);
        str = VarToString(array);
        printf(STR_PRI"\n", STR_EXPAND(str));
        StrFree(&str);

        VarFree(&array);

        MakeDirectoryRecursive(StrLit("test/subfolder/subsubfolder"));
        MakeDirectoryRecursive(StrLit("test/makes/directories/"));

        CopyDirectory("test", "test_copy");
        return 0;
    }
#endif // ONLY_TESTS


    STATE.pages_folder = StrLit("./pages/");
    STATE.templates_folder = StrLit("./templates/");
    STATE.includes_folder = StrLit("./includes/");
    STATE.config = LoadConfig("site.cfg");
    Variant output_folder_var = GetConfig(StrLit("output_folder"));
    STATE.output_folder = (String){0};
    if (output_folder_var.type == VAR_STRING)
    {
        STATE.output_folder = output_folder_var.as.string;
        MakeDirectoryRecursive(STATE.output_folder);
    }


    Variant copy_to_output_var = GetConfig(StrLit("copy_to_output"));
    if (copy_to_output_var.type == VAR_STRING)
    {
        
        String* source = VarAsString(&copy_to_output_var);
        
        if (source)
        {
            String dest = StrMakeOnStack(512);
            dest.flags |= STR_FLAG_FIXED_SIZE;
            StrPathAppend(&dest, STATE.output_folder);
            StrPathAppend(&dest, *source);
            StrNullTerminate(&dest);
            CopyDirectory(StrTempCstr(*source), dest.buffer);
        }
    }
    else if (copy_to_output_var.type == VAR_ARRAY)
    {
        Array* copy_to_output = VarAsArray(&copy_to_output_var);
        String dest = StrMakeOnStack(512);
        dest.flags |= STR_FLAG_FIXED_SIZE;
        for (int i = 0; i < copy_to_output->count; i++)
        {
            String* source = VarAsString(&copy_to_output->items[i]);
            
            if (source)
            {
                StrClear(&dest);
                StrPathAppend(&dest, STATE.output_folder);
                StrPathAppend(&dest, *source);
                StrNullTerminate(&dest);
                CopyDirectory(StrTempCstr(*source), dest.buffer);
            }
        }
    }


    StringArray posts = {0};
    Variant posts_var = GetConfig(StrLit("posts"));
    Array* posts_to_add = VarAsArray(&posts_var);
    if (posts_to_add)
    {
        for (int i = 0; i < posts_to_add->count; i++)
        {
            String* post_path = VarAsString(&posts_to_add->items[i]);
            if (post_path)
            {
                ra_append(&posts, StrCopy(*post_path));
            }
        }
    }

    Variant posts_folder_var = GetConfig(StrLit("posts_folder"));
    if (posts_folder_var.type == VAR_STRING)
    {
        ScanDirectoryFiles(posts_folder_var.as.string, &posts, true);
    }

    String articles_list_content = {0};

    for (int i = 0; i < posts.count; i++)
    {
        printf(STR_PRI"\n", STR_EXPAND(posts.items[i]));
        Page page = PageLoad(posts.items[i]);
        
        STATE.current_metadata = &page.metadata; // TODO: Create a stack of metadata to go through instead of this awkwardness
        String expanded = ExpandTemplate("templates/post_list_item.html");
        StrAppend(&articles_list_content, expanded);
        StrFree(&expanded);

        PageExport(&page);
        PageFree(&page);
        
    }

    DictionarySet(&STATE.config, StrLit("post_list_content"), VarStr(articles_list_content));
    StrFree(&articles_list_content);


    StringArray pages = {0};
    Variant sources_var = GetConfig(StrLit("pages"));
    Array* sources_to_add = VarAsArray(&sources_var);
    if (sources_to_add)
    {
        for (int i = 0; i < sources_to_add->count; i++)
        {
            String* source = VarAsString(&sources_to_add->items[i]);
            if (source)
            {
                ra_append(&pages, StrCopy(*source));
            }
        }
    }

    Variant pages_folder_var = GetConfig(StrLit("pages_folder"));
    if (pages_folder_var.type == VAR_STRING)
    {
        ScanDirectoryFiles(pages_folder_var.as.string, &pages, true);
    }

    for (int i = 0; i < pages.count; i++)
    {
        printf(STR_PRI"\n", STR_EXPAND(pages.items[i]));
        Page page = PageLoad(pages.items[i]);
        PageProcess(&page);
        PageExport(&page);
        PageFree(&page);
    }

    for (int i = 0; i < pages.count; i++)
    {
        StrFree(&pages.items[i]);
    }
    ra_free(&pages);

    for (int i = 0; i < posts.count; i++)
    {
        StrFree(&posts.items[i]);
    }
    ra_free(&posts);

    //
    // Global cleanup
    //

    DictionaryFree(&STATE.config);
}


//
// IMPLEMENTATION
//

Page PageLoad(String path)
{
    Page result = {0};
    result.source_path = StrCopy(path);
    result.file = LoadEntireFile(StrTempCstr(path));
    if (result.file.length == 0)
    {
        return (Page){0};
    }

    size_t offset = 0;
    result.metadata = ParseMetadata(result.file, &offset);
    result.content_window = StrMakeWindow(result.file, offset, result.file.length - offset);

    Variant path_param = DictionaryGet(result.metadata, StrLit("path"));
    String url_str = {0};
    if (path_param.type != VAR_STRING)
    {
        size_t extension_separator = StrFindReverse(result.source_path, StrLit("."));
        if (extension_separator == StrInvalidIndex)
        {
            extension_separator = result.source_path.length;
        }
        size_t filename_separator = StrFindReverse(result.source_path, StrLit("/"));
        if (filename_separator == StrInvalidIndex)
        {
            filename_separator = 0;
        }
        url_str = StrMakeWindow(result.source_path, filename_separator, extension_separator - filename_separator);
        DictionarySet(&result.metadata, StrLit("path"), VarStr(url_str));
    }

    return result;
}

void PageProcess(Page* page)
{
    STATE.current_metadata = &page->metadata;

    String expanded_page = ExpandTemplateStr(page->content_window);

    if (StrEndsWith(page->source_path, StrLit(".md")))
    {
        PageElementArray elements = ParseMarkdown(expanded_page);
        String html_output = PageToHtml(elements);

        // NOTE: The strings in this array should all be owned by expanded_page
        ra_free(&elements);
        StrFree(&expanded_page);

        expanded_page = html_output;
    }
    
    DictionarySet(STATE.current_metadata, StrLit("content"), VarStr(expanded_page));


    String template_path = StrMakeOnStack(512);
    Variant template = DictionaryGet(*STATE.current_metadata, StrLit("template"));
    String* template_str = VarAsString(&template);
    bool has_template = template_str;
    if (template_str)
    {
        StrPathAppend(&template_path, STATE.templates_folder);
        StrPathAppend(&template_path, *template_str);
    }

    String output = {0};
    if (has_template)
    {
        output = ExpandTemplate(StrTempCstr(template_path));
        StrFree(&expanded_page);
    }
    else
    {
        output = expanded_page;
    }

    page->processed_content = output;
    STATE.current_metadata = NULL;
}


void PageExport(Page* page)
{
    Variant path_param = DictionaryGet(page->metadata, StrLit("path"));
    String path_str = {0};
    if (path_param.type == VAR_STRING)
    {
        path_str = path_param.as.string;
    }

    if (path_str.length > 0)
    {
        String out_path = StrMakeOnStack(512);
        StrPathAppend(&out_path, STATE.output_folder);

        if (StrEndsWith(path_str, StrLit("index")))
        {
            path_str = StrTrimEnd(path_str, StrLit("index").length);
        }
        
        StrPathAppend(&out_path, path_str);
        if (MakeDirectoryRecursive(out_path))
        {
            String output = page->processed_content;
            StrPathAppend(&out_path, StrLit("index.html"));
            
            WriteFile(StrTempCstr(out_path), output);
        }
        else
        {
            printf("ERROR: Could not create directory %s", StrTempCstr(out_path));
        }
    }
    else
    {
        printf("ERROR: Could not determine path for page %s", StrTempCstr(page->source_path));
    }
}

void PageFree(Page* page)
{
    StrFree(&page->source_path);
    StrFree(&page->file);
    StrFree(&page->processed_content);
    page->content_window = (String){0};

    DictionaryFree(&page->metadata);
}


String LoadEntireFile(const char* filepath)
{
    FILE* file = fopen(filepath, "r");
    if (!file)
    {
        printf("Couldn't open file %s in function %s\n", filepath, __func__);
        return (String){0};
    }
    fseek(file, 0, SEEK_END);
    int size = ftell(file);
    fseek(file, 0, SEEK_SET);

    String string = {0};

    StrExpandTo(&string, size);

    fread(string.buffer, size, 1, file);
    string.length = size;

    fclose(file);

    return string;
}

void WriteFile(const char* filepath, String text)
{
    FILE* file = fopen(filepath, "w");
    fwrite(text.buffer, text.length, 1, file);
    fclose(file);
}


String ExpandTemplate(const char* filepath)
{
    String file_data = LoadEntireFile(filepath);
    String output = ExpandTemplateStr(file_data);
    StrFree(&file_data);
    return output;
}

String ExpandTemplateStr(String template)
{
    String output = (String){0};
    String it = template;
    size_t start = StrFind(it, StrLit("{%"));
    while (start != StrInvalidIndex) {
        StrAppend(&output, StrMakeWindow(it, 0, start));
        it = StrMakeWindow(it, start, it.length - start);
        size_t end = StrFind(it, StrLit("%}"));
        
        String key = StrMakeWindow(it, 2, end - 2);
        key = TrimSpacesBegin(key);

        if (StrBeginsWith(key, StrLit("include")))
        {
            String include = StrTrimBegin(key, StrLit("include").length);

            String include_path = StrMakeOnStack(512);
            StrPathAppend(&include_path, STATE.includes_folder);
            StrPathAppend(&include_path, TrimSpaces(include));

            Page page = PageLoad(include_path);

            Dictionary* metadata = STATE.current_metadata; // TODO: Make a stack of metadata so this doesn't need to be done
            PageProcess(&page);
            STATE.current_metadata = metadata;


            size_t indent_it = template.length - it.length - 1;
            int indent_count = 0;
            // TODO: Handle tabs and spaces
            while (indent_it > 0 && indent_it < template.length && template.buffer[indent_it] == ' ')
            {
                indent_count++;
                indent_it--;
            }
            
            // TODO: Fix indentation. Take indentation of template and add it to each line
            String content_it = page.processed_content;
            bool first_line = true;
            while (content_it.length > 0)
            {
                size_t line_end = StrFind(content_it, StrLit("\n"));
                String line = StrMakeWindow(content_it, 0, line_end == StrInvalidIndex ? line_end : line_end + 1);
                if (!first_line)
                {
                    for (int i = 0; i < indent_count; i++)
                    {
                        StrAppend(&output, StrLit(" "));
                    }
                }
                StrAppend(&output, line);
                content_it = StrTrimBegin(content_it, line.length);
                first_line = false;
            }
            PageFree(&page);
        }
        else
        {
            key = TrimSpacesEnd(key);
    
            Variant value = DictionaryGet(*STATE.current_metadata, key);
            if (value.type == VAR_NIL)
            {
                value = GetConfig(key);
            }
            String value_str = StrMakeOnStack(256);
            VarToStringInPlace(value, &value_str);
            StrAppend(&output, value_str);
            StrFree(&value_str);
        }


        it = StrMakeWindow(it, end + 2, it.length - end - 2);
        
        start = StrFind(it, StrLit("{%"));
    }
    StrAppend(&output, it);
    return output;
}

Dictionary LoadConfig(const char* filepath)
{
    String file = LoadEntireFile(filepath);

    Dictionary config = ParseConfig(file);

    StrFree(&file);
    return config;
}

Variant GetConfig(String key)
{
    return DictionaryGet(STATE.config, key);
}

String GetConfigString(String key)
{
    Variant value = DictionaryGet(STATE.config, key);
    String* value_str = VarAsString(&value);
    return value_str ? *value_str : (String){0};
}


void ParseMarkdownInlines(PageElementArray* items, String text)
{
    // NOTE: Text
    String it = text;
    size_t advance = 0;
    while (it.length > 0) {
        if (StrBeginsWith(it, StrLit("[")) || StrBeginsWith(it, StrLit("![")))
        {
            if (advance > 0)
            {
                String content = StrMakeWindow(text, 0, advance);
                ra_append(items, ((PageElement){ .type = PE_TEXT, .content = content }));
                text = StrTrimBegin(text, content.length);
            }
            
            bool is_image = it.buffer[0] == '!';
            size_t text_open = StrFind(it, StrLit("["));
            size_t text_close = StrFind(it, StrLit("]"));
            size_t other_text_open = StrFindFrom(it, StrLit("["), text_open + 1);
            if (text_close < other_text_open && text_close != StrInvalidIndex)
            {
                if (text_close + 1 < it.length) // We have more text to parse
                {
                    size_t url_open = text_close + 1;
                    size_t url_close = StrFindFrom(it, StrLit(")"), url_open);
                    size_t other_url_open = StrFindFrom(it, StrLit("("), url_open + 1);

                    if (url_open < other_url_open && url_open != StrInvalidIndex)
                    {
                        String content = StrMakeWindow(it, text_open + 1, text_close - (text_open + 1));
                        String link = StrMakeWindow(it, url_open + 1, url_close - url_open - 1);
                        
                        ra_append(items, ((PageElement){ .type = is_image ? PE_IMAGE : PE_LINK, .content = link }));
                        ParseMarkdownInlines(items, content);
                        ra_append(items, ((PageElement){ .type = is_image ? PE_IMAGE_END : PE_LINK_END }));
                        
                        it = StrTrimBegin(text, url_close + 1);
                        text = it;
                        advance = 0;
                    }

                }
            }

        }

        if (StrBeginsWith(it, StrLit("***")))
        {
            if (advance > 0)
            {
                String content = StrMakeWindow(text, 0, advance);
                ra_append(items, ((PageElement){ .type = PE_TEXT, .content = content }));
                text = StrTrimBegin(text, content.length);
            }

            ra_append(items, (PageElement){ .type = PE_BOLD });
            ra_append(items, (PageElement){ .type = PE_ITALIC });
            it = StrTrimBegin(it, 3);

            text = it;
            advance = 0;
        }
        else if (StrBeginsWith(it, StrLit("**")))
        {
            if (advance > 0)
            {
                String content = StrMakeWindow(text, 0, advance);
                ra_append(items, ((PageElement){ .type = PE_TEXT, .content = content }));
                text = StrTrimBegin(text, content.length);
            }

            ra_append(items, (PageElement){ .type = PE_BOLD });
            it = StrTrimBegin(it, 2);

            text = it;
            advance = 0;

        }
        else if (StrBeginsWith(it, StrLit("*")))
        {
            if (advance > 0)
            {
                String content = StrMakeWindow(text, 0, advance);
                ra_append(items, ((PageElement){ .type = PE_TEXT, .content = content }));
                text = StrTrimBegin(text, content.length);
            }

            ra_append(items, (PageElement){ .type = PE_ITALIC });
            it = StrTrimBegin(it, 1);

            text = it;
            advance = 0;
        }
        else
        {
            it = StrTrimBegin(it, 1);
            advance += 1;
        }
    }


    if (advance > 0)
    {
        String content = StrMakeWindow(text, 0, advance);
        ra_append(items, ((PageElement){ .type = PE_TEXT, .content = content }));
        text = StrTrimBegin(text, content.length);
    }
}

bool IsHeading(String str)
{
    int i = 0;
    for (i = 0; i < 6; i++)
    {
        if (str.length < i)
        {
            return false;
        }
        if (str.buffer[i] != '#')
        {
            break;
        }
    }

    return str.buffer[i] == ' ';
}

PageElementArray ParseMarkdown(String markdown)
{
    PageElementArray items = {0};
    String it = StrMakeWindow(markdown, 0, markdown.length);

    // Check for meta
    if (StrBeginsWith(it, StrLit("---")))
    {
        size_t advance = 0;

        String meta_it = StrTrimBegin(it, 3);
        advance += 3;
        if (StrBeginsWith(meta_it, StrLit("\n")) || StrBeginsWith(meta_it, StrLit("\r")))
        {
            meta_it = StrTrimBegin(meta_it, 1);
            advance += 1;
        }

        size_t end = StrFind(meta_it, StrLit("---"));
        advance += end + 3;
        if (end != StrInvalidIndex)
        {
            meta_it = StrMakeWindow(meta_it, 0, end);

            PageElement item = {0};
            item.type = PE_META;
            item.content = meta_it;
            ra_append(&items, item);

            it = StrTrimBegin(it, advance);
        }
    }


    while (it.length > 0)
    {
        String block_text = it;
        // NOTE: Block items

        if (StrFind(it, StrLit("\n")) == 0)
        {
            // We can skip the blank line
            it = StrTrimBegin(it, 1);
        }
        else if (IsHeading(it))
        {
            size_t end = StrFind(it, StrLit("\n"));
            end = (end == StrInvalidIndex ? it.length : end);
            
            block_text = StrMakeWindow(it, 0, end);
            int level = 0;
            while(StrBeginsWith(block_text, StrLit("#")))
            {
                block_text = StrTrimBegin(block_text, 1);
                level++;
            }

            block_text = StrTrimBegin(block_text, 1);

            ra_append(&items, ((PageElement){.type = PE_HEADING, .level = level }));
            ParseMarkdownInlines(&items, block_text);
            ra_append(&items, ((PageElement){.type = PE_HEADING_END, .level = level }));

            it = StrTrimBegin(it, end + 1);

        }
        else if (StrBeginsWith(it, StrLit("* ")) || StrBeginsWith(it, StrLit("- ")) || StrBeginsWith(it, StrLit("+ ")))
        {
            // TODO: List item
            size_t end = StrFind(it, StrLit("\n"));
            it = StrTrimBegin(it, end == StrInvalidIndex ? it.length : end);
        }
        else if (StrBeginsWith(it, StrLit("> ")))
        {
            // TODO: Blockquote

            // Count "> " and add begin/end tags

            size_t end = StrFind(it, StrLit("\n"));
            it = StrTrimBegin(it, end == StrInvalidIndex ? it.length : end);
        }
        else // Paragraph
        {
            size_t end = StrFind(it, StrLit("\n\n"));
            end = (end == StrInvalidIndex ? it.length : end);
            ra_append(&items, (PageElement){.type = PE_PARAGRAPH_BEGIN});

            block_text = StrMakeWindow(it, 0, end);
            
            ParseMarkdownInlines(&items, block_text);
            
            ra_append(&items, (PageElement){.type = PE_PARAGRAPH_END});
            
            it = StrTrimBegin(it, end + 2);
        }

       
    }

    return items;
}

String PageToHtml(PageElementArray markdown)
{
    String result = {0};

    bool is_bold = false;
    bool is_italic = false;

    for (int i = 0; i < markdown.count; i++)
    {
        PageElement* item = &markdown.items[i];
        switch (item->type) {
            case PE_TEXT:{
                StrAppend(&result, item->content);
            } break;

            case PE_HEADING:{
                StrAppend(&result, StrLit("<h"));
                char str[2] = {"0123456789"[item->level], 0};
                StrAppend(&result, Str(str));
                StrAppend(&result, StrLit(">"));
            } break;

            case PE_HEADING_END:{
                StrAppend(&result, StrLit("</h"));
                char str[2] = {"0123456789"[item->level], 0};
                StrAppend(&result, Str(str));
                StrAppend(&result, StrLit(">\n"));
            } break;

            case PE_PARAGRAPH_BEGIN:{
                StrAppend(&result, StrLit("<p>"));
            } break;

            case PE_PARAGRAPH_END:{
                StrAppend(&result, StrLit("</p>\n"));
            } break;

            case PE_LINK:{
                StrAppend(&result, StrLit("<a href=\""));
                StrAppend(&result, item->content);
                StrAppend(&result, StrLit("\">"));
            } break;

            case PE_LINK_END:{
                StrAppend(&result, StrLit("</a>"));
            } break;


            case PE_IMAGE:{
                StrAppend(&result, StrLit("<img src=\""));
                StrAppend(&result, item->content);
                StrAppend(&result, StrLit("\" alt=\">"));
                

                // NOTE: This is kind of hacky, we're getting all the text content of any items withing the image
                for (int j = i + 1; j < markdown.count; j++)
                {
                    if (markdown.items[j].type == PE_IMAGE_END)
                    {
                        i = j - 1;
                        break;
                    }
                    StrAppend(&result, markdown.items[j].content);
                }

                StrAppend(&result, StrLit("\">"));

            } break;

            case PE_IMAGE_END:{
                StrAppend(&result, StrLit("</img>"));
            } break;

            case PE_BOLD:{
                if (!is_bold)
                {
                    StrAppend(&result, StrLit("<strong>"));
                    is_bold = true;
                }
                else
                {
                    StrAppend(&result, StrLit("</strong>"));
                    is_bold = false;
                }
            } break;

            case PE_ITALIC:{
                if (!is_italic)
                {
                    StrAppend(&result, StrLit("<em>"));
                    is_italic = true;
                }
                else
                {
                    StrAppend(&result, StrLit("</em>"));
                    is_italic = false;
                }
            } break;

        }
    }
    return result;
}

Dictionary ParseMetadata(String text, size_t* metadata_end)
{
    size_t begin = StrFind(text, StrLit("---"));
    size_t next = StrFindFrom(text, StrLit("\n"), begin);
    size_t end = StrFindFrom(text, StrLit("---"), next);

    if (begin == StrInvalidIndex || end == StrInvalidIndex)
    {
        return (Dictionary){0};
    }
    
    String it = StrMakeWindow(text, next + 1, end - (next + 1));
    if (it.length > 0 && metadata_end)
    {
        *metadata_end = end + 3;
    }

    return ParseConfig(it);
}

Dictionary ParseConfig(String text)
{
    Dictionary config = {0};
    while (text.length > 0)
    {
        text = TrimSpacesBegin(text);
        size_t split = StrFind(text, StrLit(":"));
        
        String key = StrMakeWindow(text, 0, split);
        key = TrimSpaces(key);

        text = StrTrimBegin(text, split + 1);

        if (key.length > 0)
        {            
            Variant value = ParseVariantIterative(&text);

            ra_append(&config.keys, StrCopy(key));
            ra_append(&config.values, value);
        }
        else
        {
            size_t line_end = StrFind(text, StrLit("\n"));
            text = StrTrimBegin(text, line_end + 1);
        }
    }

    return config;
}

Variant ParseVariant(String text)
{
    return ParseVariantIterative(&text);
}

Variant ParseVariantIterative(String* out_it)
{
    String text = *out_it;
    text = TrimSpacesBegin(text);
    if (text.length == 0)
    {
        *out_it = text;
        return VarNil();
    }
    
    // Parse string
    if (text.buffer[0] == '"')
    {
        String result_str = {0};

        size_t it = 1;
        size_t copy_begin = it;
        while (it < text.length)
        {
            // TOML escape sequences
            // \b         - backspace       (U+0008)
            // \t         - tab             (U+0009)
            // \n         - linefeed        (U+000A)
            // \f         - form feed       (U+000C)
            // \r         - carriage return (U+000D)
            // \e         - escape          (U+001B)
            // \"         - quote           (U+0022)
            // \\         - backslash       (U+005C)
            // \xHH       - unicode         (U+00HH)
            // \uHHHH     - unicode         (U+HHHH)
            // \UHHHHHHHH - unicode         (U+HHHHHHHH)
            if (text.buffer[it] == '\\')
            {
                char next = text.buffer[it + 1];
                const char escape_results[] = {0x08, 0x09, 0x0A, 0x0C, 0x0D, 0x1B, 0x22, 0x5C};
                const char escape_chars[] = "btnfre\"\\xuU";
                size_t escape_index = StrFind(StrLit(escape_chars), Str((char[2]){ next, 0 }));
                if (escape_index != StrInvalidIndex)
                {
                    // Copy chunk until \ character
                    if (it > copy_begin)
                    {
                        StrAppend(&result_str, StrMakeWindow(text, copy_begin, it - copy_begin));
                    }

                    switch (escape_chars[escape_index])
                    {
                        case 'b': 
                        case 't':
                        case 'n':
                        case 'f':
                        case 'r':
                        case 'e':
                        case '"':
                        case '\\': {
                            char escape_result = escape_results[escape_index];
                            StrAppend(&result_str, Str((char[2]){ escape_result, 0 }));
                            it += 2; // Skip \ and escape character
                        } break;

                        case 'x': {
                            // TODO: Parse 2 digit hex and insert UTF-8 sequence
                            printf("NOT IMPLEMENTED: Unicode escape characters not implemented\n");
                            it += 4; // Skip \xHH
                        } break;

                        case 'u': {
                            // TODO: Parse 4 digit hex and insert UTF-8 sequence
                            printf("NOT IMPLEMENTED: Unicode escape characters not implemented\n");
                            it += 6; // Skip \uHHHH
                        } break;

                        case 'U': {
                            // TODO: Parse 8 digit hex and insert UTF-8 sequence
                            printf("NOT IMPLEMENTED: Unicode escape characters not implemented\n");
                            it += 10; // Skip \UHHHHHHHH
                        } break;
                    }

                    copy_begin = it;
                }
            }

            if (text.buffer[it] == '"')
            {
                // Copy any remaining characters
                if (it > copy_begin) 
                {
                    StrAppend(&result_str, StrMakeWindow(text, copy_begin, it - copy_begin));
                }
                copy_begin = it;
                break;
            }

            it++;
        }

        if (it > copy_begin) 
        {
            // Haven't found closing quote, whole parse is invalid
            printf("ERROR: Missing closing quotation mark in string...\n"); // TODO: Give more information
            StrFree(&result_str);
            StrClear(&result_str);
        }

        if (result_str.length > 0)
        {
            text = StrTrimBegin(text, it + 1);
            *out_it = text;

            Variant result = {0};
            result.type = VAR_STRING;
            result.as.string = result_str;
            return result;
        }
    }

    if (StrBeginsWith(text, StrLit("true")))
    {
        text = StrTrimBegin(text, StrLit("true").length); 
        *out_it = text;

        Variant result = {0};
        result.type = VAR_BOOLEAN;
        result.as.boolean = true;
        return result;
    }

    if (StrBeginsWith(text, StrLit("false")))
    {
        text = StrTrimBegin(text, StrLit("false").length); 
        *out_it = text;

        Variant result = {0};
        result.type = VAR_BOOLEAN;
        result.as.boolean = false;
        return result;
    }
    
    if (StrBeginsWith(text, StrLit("nil")))
    {
        text = StrTrimBegin(text, StrLit("nil").length); 
        *out_it = text;

        Variant result = {0};
        result.type = VAR_NIL;
        return result;
    }

    if (StrBeginsWith(text, StrLit("[")))
    {
        text = StrTrimBegin(text, 1);
        text = TrimSpacesBegin(text);

        Array array = {0};
        while (!StrBeginsWith(text, StrLit("]")) && text.length > 0)
        {
            Variant result = ParseVariantIterative(&text);
            size_t comma_pos = StrFind(text, StrLit(","));
            size_t close_pos = StrFind(text, StrLit("]"));
            size_t skip = comma_pos > close_pos ? close_pos : comma_pos;
            text = StrTrimBegin(text, skip + 1);
            ra_append(&array, result);
            if (close_pos < comma_pos)
            {
                break;
            }
            else
            {
                // Handle trailing comma by looking forward for closing bracket and non space characters in between
                String next = StrMakeWindow(text, 0, close_pos - (skip + 1));
                next = TrimSpaces(next);
                if (next.length == 0)
                {
                    text = StrTrimBegin(text, close_pos - (skip + 1) + 1);
                    break;
                }
            }
        }

        if (text.length == 0)
        {
            // TODO: We had an error, no closing bracket
        }
        
        StrTrimBegin(text, 1); // Trim the closing bracket
        *out_it = text;

        Variant result = {0};
        result.type = VAR_ARRAY;
        result.as.array = array;
        return result;
    }

    {
        // Parse int or float
        bool is_float = false;
        bool is_negative = text.length > 0 && text.buffer[0] == '-';
        String num_text = text;
        if (is_negative)
        {
            num_text = StrTrimBegin(num_text, 1);
            num_text = TrimSpacesBegin(num_text);
        }

        for (size_t i = 0; i < num_text.length; i++) 
        {
            if (num_text.buffer[i] == '.')
            {
                is_float = true;
                break;
            }
            else if (num_text.buffer[i] < '0' || num_text.buffer[i] > '9')
            {
                break;
            }
        }

        if (is_float)
        {
            size_t end = 0;
            for (end = 0; end < num_text.length; end++) 
            {
                if (!((num_text.buffer[end] >= '0' && num_text.buffer[end] <= '9') || num_text.buffer[end] == '.'))
                {
                    break;
                }
            }

            // NOTE: We only support decimal floats
            String str = StrMakeWindow(num_text, 0, end);
            const char* cstr = StrTempCstr(str);
            char* cstr_end = NULL;
            float result_flt = strtod(cstr, &cstr_end);
            if (cstr != cstr_end)
            {
                num_text = StrTrimBegin(num_text, str.length);
                *out_it = num_text;
    
                Variant result = {0};
                result.type = VAR_FLOATING;
                result.as.floating = result_flt * (is_negative ? -1 : 1);
                return result;
            }
        }
        else
        {
            size_t it = 0;

            int base = 10;
            if (num_text.buffer[0] == '0' && num_text.length > 1)
            {
                if (num_text.buffer[1] == 'x' || num_text.buffer[1] == 'X')
                {
                    base = 16;
                    it += 2;
                }
                else if (num_text.buffer[1] == 'b' || num_text.buffer[1] == 'B')
                {
                    base = 2;
                    it += 2;
                }
                else if (num_text.buffer[1] >= '0' && num_text.buffer[1] <= '9')
                {
                    base = 8;
                    it += 1;
                }
            }


            int result_int = 0;
            size_t end = it;
            if (base == 16)
            {
                for (end = it; end < num_text.length; end++) 
                {
                    char next = num_text.buffer[end];
                    if (!((next >= '0' && next <= '9') || (next >= 'A' && next <= 'F') || (next >= 'a' && next <= 'f')))
                    {
                        break;
                    }
                }
            }
            else if (base == 8)
            {
                for (end = it; end < num_text.length; end++) 
                {
                    char next = num_text.buffer[end];
                    if (!(next >= '0' && next <= '7'))
                    {
                        break;
                    }
                }
            }
            else if (base == 2)
            {
                for (end = it; end < num_text.length; end++) 
                {
                    char next = num_text.buffer[end];
                    if (!(next >= '0' && next <= '1'))
                    {
                        break;
                    }
                }
            }
            else
            {
                for (end = it; end < num_text.length; end++) 
                {
                    char next = num_text.buffer[end];
                    if (!(next >= '0' && next <= '9'))
                    {
                        break;
                    }
                }
            }
            String num_string = StrMakeWindow(num_text, it, end - it);
            if (num_string.length != 0)
            {
                result_int = strtol(StrTempCstr(num_string), NULL, base);
    
    
                num_text = StrTrimBegin(num_text, end);
                *out_it = num_text;
    
                Variant result = {0};
                result.type = VAR_INTEGER;
                result.as.integer = result_int * (is_negative ? -1 : 1);
                return result;
            }
        }

    }

    // Default to raw unquoted string
    {
        size_t line_end = StrFind(text, StrLit("\n"));
        String result = StrMakeWindow(text, 0, line_end);
        result = TrimSpaces(result);
        *out_it = StrTrimBegin(text, line_end + 1);
        return VarStr(result);
    }

    return (Variant){ VAR_NIL };
}

Dictionary DictionaryCopy(Dictionary dict)
{
    Dictionary copy = {0};
    ra_reserve(&copy.keys, dict.keys.count);
    ra_reserve(&copy.values, dict.keys.count);
    
    for (int i = 0; i < dict.keys.count; i++)
    {
        ra_append(&copy.keys, StrCopy(dict.keys.items[i]));
        ra_append(&copy.values, VarCopy(dict.values.items[i]));
    }

    return copy;
}


void DictionaryFree(Dictionary* dict)
{
    for (int i = 0; i < dict->keys.count; i++)
    {
        StrFree(&dict->keys.items[i]);
        VarFree(&dict->values.items[i]);
    }
    ra_free(&dict->keys);
    ra_free(&dict->values);
}

bool DictionaryHasKey(Dictionary dict, String key)
{
    for (int i = 0; i < dict.keys.count; i++)
    {
        if (StrEqual(dict.keys.items[i], key))
        {
            return true;
        }
    }

    return false;
}

Variant DictionaryGet(Dictionary dict, String key)
{
    for (int i = 0; i < dict.keys.count; i++)
    {
        if (StrEqual(dict.keys.items[i], key))
        {
            return dict.values.items[i];
        }
    }

    return VarNil();
}

void DictionarySet(Dictionary* dict, String key, Variant value)
{
    bool found = false;
    for (int i = 0; i < dict->keys.count; i++)
    {
        if (StrEqual(dict->keys.items[i], key))
        {
            StrFree(&dict->keys.items[i]);
            dict->keys.items[i] = key;
            VarFree(&dict->values.items[i]);
            dict->values.items[i] = value;
            found = true;
            break;
        }
    }

    if (!found)
    {
        ra_append(&dict->keys, key);
        ra_append(&dict->values, value);
    }

}

Array ArrayCopy(Array array)
{
    Array copy = {0};
    ra_reserve(&copy, array.count);
    
    for (int i = 0; i < array.count; i++)
    {
        copy.items[i] = VarCopy(array.items[i]);
    }

    return copy;
}


void ArrayFree(Array* array)
{
    for (int i = 0; i < array->count; i++)
    {
        VarFree(&array->items[i]);
    }
    ra_free(array);
}

void ArrayPush(Array* array, Variant variant)
{
    ra_append(array, variant);
}


void VarPrint(Variant var)
{
    switch (var.type)
    {
        case VAR_NIL:{
            printf("%s\n", VariantNames[var.type]);
        } break;

        case VAR_STRING: {
            printf("%s:\""STR_PRI"\"\n", VariantNames[var.type], STR_EXPAND(var.as.string));
        } break;

        case VAR_INTEGER: {
            printf("%s:%d\n", VariantNames[var.type], var.as.integer);
        } break;

        case VAR_FLOATING: {
            printf("%s:%f\n", VariantNames[var.type], var.as.floating);
        } break;

        case VAR_BOOLEAN: {
            printf("%s:%s\n", VariantNames[var.type], var.as.boolean ? "true" : "false");
        } break;

        case VAR_ARRAY: {
            printf("%s:(%zd)\n", VariantNames[var.type], var.as.array.count);
            for (int i = 0; i < var.as.array.count; i++)
            {
                VarPrint(var.as.array.items[i]);
            }
        } break;

        case VAR_DICTIONARY: {
            printf("%s:(%zd)\n", VariantNames[var.type], var.as.dictionary.keys.count);
            for (int i = 0; i < var.as.dictionary.keys.count; i++)
            {
                printf("\""STR_PRI"\":", STR_EXPAND(var.as.dictionary.keys.items[i]));
                VarPrint(var.as.dictionary.values.items[i]);
            }
        } break;

        default: {
            printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", var.type, __func__);
        } break;
    }
}

Variant VarNil()
{
    Variant result = {0};
    result.type = VAR_NIL;
    return result;
}

// NOTE: A copy of the string will be created
Variant VarStr(String value)
{
    Variant result = {0};
    result.type = VAR_STRING;
    result.as.string = StrCopy(value);
    return result;
}

// NOTE: A copy of the string will be created
Variant VarCStr(const char* value)
{
    Variant result = {0};
    result.type = VAR_STRING;
    result.as.string = StrCopy(Str(value)); // NOTE: We need an extra copy here because Str returns a window
    return result;
}


Variant VarInt(int value)
{
    Variant result = {0};
    result.type = VAR_INTEGER;
    result.as.integer = value;
    return result;
}

Variant VarFloat(float value)
{
    Variant result = {0};
    result.type = VAR_FLOATING;
    result.as.floating = value;
    return result;
}

Variant VarBool(bool value)
{
    Variant result = {0};
    result.type = VAR_BOOLEAN;
    result.as.boolean = value;
    return result;
}

// NOTE: A copy of the array and all of it's contents will be created
Variant VarArray(Array array)
{
    Variant result = {0};
    result.type = VAR_ARRAY;
    result.as.array = ArrayCopy(array);

    return result;
}

// NOTE: A copy of the dictionary and all of it's contents will be created
Variant VarDictionary(Dictionary dictionary)
{
    Variant result = {0};
    result.type = VAR_DICTIONARY;
    result.as.dictionary = DictionaryCopy(dictionary);
    return result;
}


Variant VarCopy(Variant value)
{
    if (value.type == VAR_STRING)
    {
        return VarStr(value.as.string);
    }

    if (value.type == VAR_ARRAY)
    {
        return VarArray(value.as.array);
    }

    if (value.type == VAR_DICTIONARY)
    {
        return VarDictionary(value.as.dictionary);
    }

    return value;
}


void VarFree(Variant* var)
{
    if (var->type == VAR_STRING)
    {
        StrFree(&var->as.string);
    }
    else if (var->type == VAR_ARRAY)
    {
        ArrayFree(&var->as.array);
    }
    else if (var->type == VAR_DICTIONARY)
    {
        DictionaryFree(&var->as.dictionary);
    }
    var->type = VAR_NIL;
}

bool VarEqual(Variant lhs, Variant rhs)
{
    bool can_compare = lhs.type == rhs.type
        || lhs.type == VAR_BOOLEAN 
        || rhs.type == VAR_BOOLEAN
        || (lhs.type == VAR_INTEGER && rhs.type == VAR_FLOATING)
        || (lhs.type == VAR_FLOATING && rhs.type == VAR_INTEGER);
    if (!can_compare)
    {
        return false;
    }

    if (lhs.type == rhs.type)
    {
        switch (lhs.type)
        {
            case VAR_NIL:
                return true;
            case VAR_STRING:
                return StrEqual(lhs.as.string, rhs.as.string);
            case VAR_INTEGER:
                return lhs.as.integer == rhs.as.integer;
            case VAR_FLOATING:
                return lhs.as.floating == rhs.as.floating;
            case VAR_BOOLEAN:
                return lhs.as.boolean == rhs.as.boolean;
            case VAR_ARRAY:
                return lhs.as.array.items == rhs.as.array.items;
            case VAR_DICTIONARY:
                return lhs.as.dictionary.keys.items == rhs.as.dictionary.keys.items && lhs.as.dictionary.values.items == rhs.as.dictionary.values.items;
            
            default:
                printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", lhs.type, __func__);
                return false;
        }
        return false;
    }

    if (lhs.type == VAR_BOOLEAN || rhs.type == VAR_BOOLEAN)
    {
        return VarToBool(lhs) == VarToBool(rhs);
    }

    if ((lhs.type == VAR_INTEGER && rhs.type == VAR_FLOATING) || (lhs.type == VAR_FLOATING && rhs.type == VAR_INTEGER))
    {
        return VarToFloat(lhs) == VarToFloat(rhs);
    }

    return false;
}

String* VarAsString(Variant* var)
{
    return var->type == VAR_STRING ? &(var->as.string) : NULL;
}

int* VarAsInteger(Variant* var)
{
    return var->type == VAR_INTEGER ? &(var->as.integer) : NULL;
}

float* VarAsFloat(Variant* var)
{
    return var->type == VAR_FLOATING ? &(var->as.floating) : NULL;
}

bool* VarAsBool(Variant* var)
{
    return var->type == VAR_BOOLEAN ? &(var->as.boolean) : NULL;
}

Array* VarAsArray(Variant* var)
{
    return var->type == VAR_ARRAY ? &(var->as.array) : NULL;
}

Dictionary* VarAsDictionary(Variant* var)
{
    return var->type == VAR_DICTIONARY ? &(var->as.dictionary) : NULL;
}


String VarToString(Variant var)
{
    String result = {0};
    VarToStringInPlace(var, &result);
    return result;
}

void VarToStringInPlace(Variant var, String* string)
{
    switch (var.type) 
    {
        case VAR_NIL: {
            StrAppend(string, StrLit("nil"));
        } break;

        case VAR_STRING: {
            StrAppend(string, var.as.string);
        } break;

        case VAR_INTEGER: {
            StrAppend(string, StrTempSprintf("%d", var.as.integer));
        } break;

        case VAR_FLOATING: {
            StrAppend(string, StrTempSprintf("%f", var.as.floating));
        } break;

        case VAR_BOOLEAN: {
            StrAppend(string, var.as.boolean ? StrLit("true") : StrLit("false"));
        } break;

        case VAR_ARRAY: {
            StrAppend(string, StrLit("[ "));
            for (int i = 0; i < var.as.array.count; i++)
            {
                bool is_string = var.as.array.items[i].type == VAR_STRING;
                if (is_string)
                {
                    StrAppend(string, StrLit("\""));
                }

                VarToStringInPlace(var.as.array.items[i], string);

                if (is_string)
                {
                    StrAppend(string, StrLit("\""));
                }

                if (i != var.as.array.count - 1)
                {
                    StrAppend(string, StrLit(", "));
                }

            }
            StrAppend(string, StrLit(" ]"));
        } break;

        case VAR_DICTIONARY: {
            Dictionary* dictionary = VarAsDictionary(&var);
            StrAppend(string, StrLit("{ "));
            for (int i = 0; i < dictionary->keys.count; i++)
            {
                StrAppend(string, dictionary->keys.items[i]);
                StrAppend(string, StrLit(": "));


                bool is_string = dictionary->values.items[i].type == VAR_STRING;
                if (is_string)
                {
                    StrAppend(string, StrLit("\""));
                }

                VarToStringInPlace(dictionary->values.items[i], string);

                if (is_string)
                {
                    StrAppend(string, StrLit("\""));
                }

                if (i != dictionary->values.count - 1)
                {
                    StrAppend(string, StrLit(", "));
                }

            }
            StrAppend(string, StrLit(" }"));
        } break;

        default: {
            printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", var.type, __func__);
        } break;
    }
}

int VarToInteger(Variant var)
{
    switch (var.type)
    {
        case VAR_NIL: {
            return 0;
        } break;
        
        case VAR_INTEGER: {
            return var.as.integer;
        } break;

        case VAR_FLOATING: {
            return (int)var.as.floating;
        } break;

        case VAR_BOOLEAN: {
            return var.as.boolean ? 1 : 0;
        } break;

        case VAR_STRING:
        case VAR_ARRAY: {
            printf("ERROR: Cannot convert type %s(%d) into an Integer.\n", VariantNames[var.type], var.type);
        } break;

        default: {
            printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", var.type, __func__);
        } break;
    }
    return 0;
}

float VarToFloat(Variant var)
{
    switch (var.type)
    {
        case VAR_NIL: {
            return 0.f;
        } break;

        case VAR_INTEGER: {
            return var.as.integer;
        } break;

        case VAR_FLOATING: {
            return var.as.floating;
        } break;

        case VAR_BOOLEAN: {
            return var.as.boolean ? 1 : 0;
        } break;

        case VAR_STRING:
        case VAR_ARRAY: {
            printf("ERROR: Cannot convert type %s(%d) into a Float.\n", VariantNames[var.type], var.type);
        } break;

        default: {
            printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", var.type, __func__);
        } break;
    }
    return 0;
}

bool VarToBool(Variant var)
{
    switch (var.type)
    {   
        case VAR_NIL: {
            return false;
        } break;

        case VAR_STRING: {
            return var.as.string.length > 0;
        } break;

        case VAR_INTEGER: {
            return var.as.integer;
        } break;

        case VAR_FLOATING: {
            return var.as.floating;
        } break;

        case VAR_BOOLEAN: {
            return var.as.boolean;
        } break;

        case VAR_ARRAY: {
            return var.as.array.count > 0;
        } break;

        default: {
            printf("NOT IMPLEMENTED: Unsupported type %d in function %s\n", var.type, __func__);
        } break;
    }
    return false;
}


String TrimSpaces(String string)
{
    String result = string;
    result = TrimSpacesBegin(result);
    result = TrimSpacesEnd(result);
    return result;
}


String TrimSpacesBegin(String string)
{
    String result = string;
    while (StrBeginsWith(result, StrLit(" ")) || StrBeginsWith(result, StrLit("\n")) || StrBeginsWith(result, StrLit("\r")))
    {
        result = StrTrimBegin(result, 1);
    }
    return result;
}

String TrimSpacesEnd(String string)
{
    String result = string;
    while (StrEndsWith(result, StrLit(" ")) || StrBeginsWith(result, StrLit("\n")) || StrBeginsWith(result, StrLit("\r")))
    {
        result = StrTrimEnd(result, 1);
    }
    return result;
}

#include <sys/stat.h> 

#ifdef _WIN32
    #include "dirent.h"
    
    #include <direct.h>  
    #define GETCWD _getcwd
    #define MKDIR(dir) _mkdir(dir)
    #define CHDIR _chdir
#else
    #include <dirent.h> 
    
    #include <unistd.h>
    #define GETCWD getcwd
    #define MKDIR(dir) mkdir(dir, 0777)
    #define CHDIR chdir
#endif

#include <errno.h>
#include <stdlib.h>

bool MakeDirectory(String dir)
{
    int result = 0;
    
    MKDIR(StrTempCstr(dir));

    if (result == 0 || errno == EEXIST)
    {
        return true;
    }

    return false;
}

bool MakeDirectoryRecursive(String dir)
{
    bool success = true;
    size_t it = 0; 
    while (it < dir.length)
    {
        size_t last_it = it;
        it = StrFindFrom(dir, StrLit("/"), last_it);
        if (it == StrInvalidIndex)
        {
            it = dir.length;
        }

        String part = StrMakeWindow(dir, 0, it);
        it++; // Skip the separator for the next part
        if (part.length > 0)
        {
            if (!MakeDirectory(part))
            {
                return false;
            }
        }
    }

    return success;
}


void ScanDirectoryFiles(String basePath, StringArray *files, bool scanSubdirs)
{
    // WARNING: Path can not be static or it will be reused between recursive function calls!
    String path = StrMakeOnStack(512);
    
    struct dirent *dp = NULL;
    DIR *dir = opendir(StrTempCstr(basePath));
    
    if (dir != NULL)
    {
        while (((dp = readdir(dir)) != NULL))
        {
            StrClear(&path);
            StrPathAppend(&path, basePath);
            String d_name = Str(dp->d_name);
            if (!StrEqual(d_name, StrLit(".")) && !StrEqual(d_name, StrLit("..")))
            {
                // Construct new path from our base path
                StrPathAppend(&path, d_name);
                
                if (path.length > 0)
                {
                    struct stat result = { 0 };
                    StrNullTerminate(&path);
                    stat(path.buffer, &result);

                    if (S_ISREG(result.st_mode))
                    {
                        ra_append(files, StrCopy(path));
                    }
                    else if (S_ISDIR(result.st_mode))
                    {
                        if (scanSubdirs) 
                        {
                            ScanDirectoryFiles(path, files, scanSubdirs);
                        }
                    }
                }
            }
        }

        closedir(dir);
    }
}

bool ChangeDirectory(const char *dirPath)
{
    bool result = CHDIR(dirPath);
    return (result == 0);
}

bool CopyDirectory(const char* source, const char* dest)
{
    String command = {0};
    #ifdef _WIN32
    command = StrTempSprintf("Xcopy /E /I /Y %s %s", source, dest);
    #else
    command = StrTempSprintf("cp -R -T -f %s %s", source, dest);
    #endif
    StrNullTerminate(&command);

    int result = system(command.buffer);

    StrFree(&command); // Just in case we somehow overflowed the buffer

    return result == 0;
}
