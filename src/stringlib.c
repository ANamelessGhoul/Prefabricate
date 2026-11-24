#include "stringlib.h"
#include <stdarg.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#ifndef thread_local
    #ifdef __GNUC__
        #define thread_local __thread
    #elif __STDC_VERSION__ >= 201112L
        #define thread_local _Thread_local
    #elif defined(_MSC_VER)
        #define thread_local __declspec(thread)
    #else
        #warning Could not determine your compilers version of thread_local expect stringlib errors to cause problems
        #define thread_local
    #endif
#endif // !thread_local

// NOTE: STR_REALLOC must free when n is 0
#ifndef STR_REALLOC
    #include <stdlib.h>
    #define STR_REALLOC(ptr, n) realloc((ptr), (n))
#endif // !STR_REALLOC

#ifndef STR_INITIAL_CAPACITY
    #define STR_INITIAL_CAPACITY 32
#endif // !STR_INITIAL_CAPACITY

#ifndef STR_SCRATCH_CAPACITY
    #define STR_SCRATCH_CAPACITY (1024*8)
#endif // !STR_SCRATCH_CAPACITY

#define STR_SPRINTF_CAPACITY (STR_SCRATCH_CAPACITY / 2)

#define STR_MIN(a, b) ((a) <= (b) ? (a) : (b))
#define STR_MAX(a, b) ((a) >= (b) ? (a) : (b))

static thread_local struct {
    StrError error;
    char scratch[STR_SCRATCH_CAPACITY];
    size_t scratch_index;

} STRLIB = {0};



// Internal functions
size_t CStrlen(const char* str);
void* CMemcpy(void *restrict dest, const void *restrict src, size_t n);
StrError StrExpand(String* str);

void *memmem(const void *h0, size_t k, const void *n0, size_t l);


StrError StrGetLastError()
{
    return STRLIB.error;
}

const char* StrGetErrorCstr()
{
    switch (STRLIB.error) {
        case STR_ERR_SUCCESS:
            return "No Error";
        case STR_ERR_CANT_ALLOC:
            return "Could not allocate memory";
        case STR_ERR_OUT_OF_SPACE:
            return "String out of capacity";
        case STR_ERR_CANT_MODIFY_CONST:
            return "Cannot modify const string";
        case STR_ERR_CANT_FREE_STATIC:
            return "Cannot free static string";
        case STR_ERR_CANT_REALLOC_FIXED_SIZE:
            return "Cannot free static string";
    }
    return "UNKNOWN ERROR";
}


void StrFree(String* str)
{
    if (str->flags & STR_FLAG_STATIC)
    {
        STRLIB.error = STR_ERR_CANT_FREE_STATIC;
        return;
    }

    str->buffer = STR_REALLOC(str->buffer, 0);
    str->buffer = NULL;
    str->capacity = 0;
    str->length = 0;
    str->flags = 0;
}


String Str(const char* cstr)
{
    size_t length = CStrlen(cstr);
    return (String) {
        .buffer = (char*)cstr, // NOTE: We're recording that this is const in the flags and will not write to it
        .capacity = length + 1,
        .length = length,
        .flags = STR_FLAG_STATIC | STR_FLAG_CONST,
    };
}

String StrMakeStatic(char* buffer, size_t capacity)
{
    return (String) {
        .buffer = buffer,
        .capacity = capacity,
        .flags = STR_FLAG_STATIC,
    };
}

String StrMakeWindow(String self, size_t start, size_t length)
{
    start = STR_MIN(start, self.length);

    length = STR_MIN(length, self.length - start);

    return (String) {
        .buffer = self.buffer + start,
        .length = length,
        .capacity = length,
        .flags = STR_FLAG_WINDOW,
    };
}

bool StrIsStatic(String self)
{
    return self.flags & STR_FLAG_STATIC;
}

bool StrIsConst(String self)
{
    return self.flags & STR_FLAG_CONST;
}

bool StrHasError(String self)
{
    return self.flags & STR_FLAG_ERROR;
}

bool StrEqual(String self, String other)
{
    if (self.length != other.length)
    {
        return false;
    }
    
    return StrCompare(self, other) == 0;
}


int StrCompare(String self, String other)
{
    return memcmp(self.buffer, other.buffer, STR_MIN(self.length, other.length));
}


void StrAppend(String* self, String other)
{
    if (self->flags & STR_FLAG_CONST)
    {
        STRLIB.error = STR_ERR_CANT_MODIFY_CONST;
        return;
    }

    size_t required_capacity = self->length + other.length;
    if (required_capacity > self->capacity)
    {
        if (self->flags & STR_FLAG_FIXED_SIZE)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = STR_ERR_OUT_OF_SPACE;
            return;
        }
        
        StrError error = StrExpandTo(self, required_capacity);
        if (error != STR_ERR_SUCCESS)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = error;
            return;
        }
    }

    CMemcpy(self->buffer + self->length, other.buffer, other.length);
    self->length += other.length;
}

void StrNullTerminate(String* self)
{
    if (self->flags & STR_FLAG_CONST)
    {
        self->flags |= STR_FLAG_ERROR;
        STRLIB.error = STR_ERR_CANT_MODIFY_CONST;
        return;
    }

    if (self->length + 1 >= self->capacity)
    {
        if (self->flags & STR_FLAG_FIXED_SIZE)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = STR_ERR_OUT_OF_SPACE;
            return;
        }
        
        StrError error = StrExpandTo(self, self->length + 1);
        if (error != STR_ERR_SUCCESS)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = error;
            return;
        }
    }
    
    // NOTE: We are not incrementing length here as we consider the null terminator not part of the string
    self->buffer[self->length] = 0;
}


void StrClear(String* self)
{
    self->length = 0;
}

String StrCopy(String self)
{
    String str = {0};
    StrError error = StrExpandTo(&str, self.length);
    if (error != STR_ERR_SUCCESS)
    {
        return (String){ .flags = STR_FLAG_ERROR | STR_FLAG_CONST | STR_FLAG_STATIC };
    }

    CMemcpy(str.buffer, self.buffer, self.length);
    str.length = self.length;
    return str;
}


String StrTrimBegin(String self, int amount)
{
    return StrMakeWindow(self, amount, self.length - amount);
}

String StrTrimEnd(String self, int amount)
{
    return StrMakeWindow(self, 0, self.length - amount);
}

const char* StrTempCstr(String self)
{
    if (STRLIB.scratch_index + self.length >= STR_SCRATCH_CAPACITY)
    {
        STRLIB.scratch_index = 0;
    }

    char* destination = STRLIB.scratch + STRLIB.scratch_index;
    CMemcpy(destination, self.buffer, self.length);
    STRLIB.scratch_index += self.length;
    STRLIB.scratch[STRLIB.scratch_index] = 0;
    STRLIB.scratch_index++;

    return destination;
}

String StrTempSprintf(const char* format, ...)
{
    int remaining_capacity = STR_SCRATCH_CAPACITY - STRLIB.scratch_index;
    if (remaining_capacity < STR_SPRINTF_CAPACITY)
    {
        STRLIB.scratch_index = 0;
    }


    String scratch = StrMakeStatic(STRLIB.scratch + STRLIB.scratch_index, STR_SPRINTF_CAPACITY);

    int result;
    va_list va;
    va_start(va, format);

    result = vsnprintf(scratch.buffer, scratch.capacity, format, va);

    va_end(va);

    scratch.length = STR_MIN(result, STR_SPRINTF_CAPACITY);
    STRLIB.scratch_index += scratch.length;

    return scratch;
}

size_t StrFind(String self, String other)
{
    return StrFindFrom(self, other, 0);
}

size_t StrFindFrom(String self, String other, size_t from)
{
    from = STR_MIN(from, self.length);
    void* found = memmem(self.buffer + from, self.length - from, other.buffer, other.length);
    if (found == NULL)
    {
        return StrInvalidIndex;
    }
    return (char*)found - self.buffer;
}


// NOTE: This function isn't nearly as efficient as the forward one but should be good enough for now
size_t StrFindReverse(String self, String other)
{
    if (other.length == 0)
    {
        return StrInvalidIndex;
    }

    size_t n = self.length - other.length;
    char c = other.buffer[0];
    while (n--)
    {
        // Check one character at a time for the beginning of the "needle"
        if (self.buffer[n]==c)
        {
            // Check the entire "needle" only if found the first character
            if (other.length == 1 || memcmp(self.buffer + n, other.buffer, other.length) == 0)
            {
                return n;
            }
        }
    }

    return StrInvalidIndex;
}

bool StrBeginsWith(String self, String target)
{
    for (size_t i = 0; i < target.length; i++)
    {
        if (i >= self.length || self.buffer[i] != target.buffer[i])
        {
            return false;
        }
    }
    
    return true;
}

bool StrEndsWith(String self, String target)
{
    for (size_t i = 0; i < target.length; i++)
    {
        size_t target_idx = target.length - 1 - i;
        size_t self_idx   =   self.length - 1 - i;

        if (self_idx >= self.length || self.buffer[self_idx] != target.buffer[target_idx])
        {
            return false;
        }
    }

    return true;
}


void StrPathAppend(String* self, String other)
{
    if (other.length == 0)
    {
        return;
    }

    String delimiter = Str(STR_PATH_SEPARATOR);
    bool needs_delimiter = self->length > 0 && !StrEndsWith(*self, delimiter);

    if (StrBeginsWith(other, delimiter) && self->length > 0)
    {
        other = StrMakeWindow(other, delimiter.length, other.length - delimiter.length);
    }

    size_t delimiter_length = needs_delimiter ? delimiter.length : 0;

    size_t required_capacity = self->length + other.length + delimiter_length;

    if (required_capacity > self->capacity)
    {
        if (self->flags & STR_FLAG_STATIC)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = STR_ERR_OUT_OF_SPACE;
            return;
        }
        
        StrError error = StrExpandTo(self, required_capacity);
        if (error != STR_ERR_SUCCESS)
        {
            self->flags |= STR_FLAG_ERROR;
            STRLIB.error = error;
            return;
        }
    }


    if (needs_delimiter)
    {
        StrAppend(self, delimiter);
    }
    StrAppend(self, other);
}

String StrFileExtension(String self)
{
    size_t extension_begin = StrFindReverse(self, Str("."));
    if (extension_begin == StrInvalidIndex)
    {
        return (String){ .flags = STR_FLAG_WINDOW };
    }

    return StrMakeWindow(self, extension_begin, self.length - extension_begin);
}

String StrFileName(String self)
{
    size_t filename_begin = StrFindReverse(self, Str(STR_PATH_SEPARATOR));
    if (filename_begin == StrInvalidIndex)
    {
        return (String){ .flags = STR_FLAG_WINDOW };
    }

    return StrMakeWindow(self, filename_begin, self.length - filename_begin);
}


// Helpers

size_t CStrlen(const char* str)
{
    const char* begin = str;
    for (; *str; str++){};
	return str-begin;
}

void* CMemcpy(void *restrict dest, const void *restrict src, size_t n)
{
    unsigned char *d = dest;
	const unsigned char *s = src;
	for (; n; n--) *d++ = *s++;
    return dest;
}


StrError StrExpand(String* str)
{
    return StrExpandTo(str, 0);
}

StrError StrExpandTo(String* str, size_t capacity)
{
    if (str->capacity >= capacity)
    {
        return STR_ERR_SUCCESS;
    }

    if (str->flags & STR_FLAG_FIXED_SIZE)
    {
        return STR_ERR_CANT_REALLOC_FIXED_SIZE;
    }

    size_t new_capacity = str->capacity;
    while(new_capacity < capacity)
    {
        new_capacity = (new_capacity == 0) ? (STR_INITIAL_CAPACITY) : (new_capacity * 2);
    }


    char* old_buffer = (str->flags & STR_FLAG_STATIC) ? NULL : str->buffer;
    char* new_buffer = realloc(old_buffer, new_capacity);
    if (new_buffer == NULL)
    {
        return STR_ERR_CANT_ALLOC;
    }

    str->buffer = new_buffer;
    str->capacity = new_capacity;
    // NOTE: If we managed to allocate, then we replaced our static buffer
    str->flags &= ~STR_FLAG_STATIC; 
    return STR_ERR_SUCCESS;
}




#include <stdint.h>

static char *twobyte_memmem(const unsigned char *h, size_t k, const unsigned char *n)
{
	uint16_t nw = n[0]<<8 | n[1], hw = h[0]<<8 | h[1];
	for (h+=2, k-=2; k; k--, hw = hw<<8 | *h++)
		if (hw == nw) return (char *)h-2;
	return hw == nw ? (char *)h-2 : 0;
}

static char *threebyte_memmem(const unsigned char *h, size_t k, const unsigned char *n)
{
	uint32_t nw = (uint32_t)n[0]<<24 | n[1]<<16 | n[2]<<8;
	uint32_t hw = (uint32_t)h[0]<<24 | h[1]<<16 | h[2]<<8;
	for (h+=3, k-=3; k; k--, hw = (hw|*h++)<<8)
		if (hw == nw) return (char *)h-3;
	return hw == nw ? (char *)h-3 : 0;
}

static char *fourbyte_memmem(const unsigned char *h, size_t k, const unsigned char *n)
{
	uint32_t nw = (uint32_t)n[0]<<24 | n[1]<<16 | n[2]<<8 | n[3];
	uint32_t hw = (uint32_t)h[0]<<24 | h[1]<<16 | h[2]<<8 | h[3];
	for (h+=4, k-=4; k; k--, hw = hw<<8 | *h++)
		if (hw == nw) return (char *)h-4;
	return hw == nw ? (char *)h-4 : 0;
}

#define MAX(a,b) ((a)>(b)?(a):(b))
#define MIN(a,b) ((a)<(b)?(a):(b))

#define BITOP(a,b,op) \
 ((a)[(size_t)(b)/(8*sizeof *(a))] op (size_t)1<<((size_t)(b)%(8*sizeof *(a))))

static char *twoway_memmem(const unsigned char *h, const unsigned char *z, const unsigned char *n, size_t l)
{
	size_t i, ip, jp, k, p, ms, p0, mem, mem0;
	size_t byteset[32 / sizeof(size_t)] = { 0 };
	size_t shift[256];

	/* Computing length of needle and fill shift table */
	for (i=0; i<l; i++)
		BITOP(byteset, n[i], |=), shift[n[i]] = i+1;

	/* Compute maximal suffix */
	ip = -1; jp = 0; k = p = 1;
	while (jp+k<l) {
		if (n[ip+k] == n[jp+k]) {
			if (k == p) {
				jp += p;
				k = 1;
			} else k++;
		} else if (n[ip+k] > n[jp+k]) {
			jp += k;
			k = 1;
			p = jp - ip;
		} else {
			ip = jp++;
			k = p = 1;
		}
	}
	ms = ip;
	p0 = p;

	/* And with the opposite comparison */
	ip = -1; jp = 0; k = p = 1;
	while (jp+k<l) {
		if (n[ip+k] == n[jp+k]) {
			if (k == p) {
				jp += p;
				k = 1;
			} else k++;
		} else if (n[ip+k] < n[jp+k]) {
			jp += k;
			k = 1;
			p = jp - ip;
		} else {
			ip = jp++;
			k = p = 1;
		}
	}
	if (ip+1 > ms+1) ms = ip;
	else p = p0;

	/* Periodic needle? */
	if (memcmp(n, n+p, ms+1)) {
		mem0 = 0;
		p = MAX(ms, l-ms-1) + 1;
	} else mem0 = l-p;
	mem = 0;

	/* Search loop */
	for (;;) {
		/* If remainder of haystack is shorter than needle, done */
		if (z-h < l) return 0;

		/* Check last byte first; advance by shift on mismatch */
		if (BITOP(byteset, h[l-1], &)) {
			k = l-shift[h[l-1]];
			if (k) {
				if (k < mem) k = mem;
				h += k;
				mem = 0;
				continue;
			}
		} else {
			h += l;
			mem = 0;
			continue;
		}

		/* Compare right half */
		for (k=MAX(ms+1,mem); k<l && n[k] == h[k]; k++);
		if (k < l) {
			h += k-ms;
			mem = 0;
			continue;
		}
		/* Compare left half */
		for (k=ms+1; k>mem && n[k-1] == h[k-1]; k--);
		if (k <= mem) return (char *)h;
		h += p;
		mem = mem0;
	}
}

void *memmem(const void *h0, size_t k, const void *n0, size_t l)
{
	const unsigned char *h = h0, *n = n0;

	/* Return immediately on empty needle */
	if (!l) return (void *)h;

	/* Return immediately when needle is longer than haystack */
	if (k<l) return 0;

	/* Use faster algorithms for short needles */
	h = memchr(h0, *n, k);
	if (!h || l==1) return (void *)h;
	k -= h - (const unsigned char *)h0;
	if (k<l) return 0;
	if (l==2) return twobyte_memmem(h, k, n);
	if (l==3) return threebyte_memmem(h, k, n);
	if (l==4) return fourbyte_memmem(h, k, n);

	return twoway_memmem(h, h+k, n, l);
}
