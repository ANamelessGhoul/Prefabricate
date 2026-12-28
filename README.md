# Prefabricate

Prefabricate is a simple static site generator written in C99. It comes with a simple config format, Markdown to HTML conversion, basic templating functionality and YAML-like front matter.


# Syntax

Prefabricate doesn't implement all common Markdown **yet**. The supported markdown is as follows.

## Headings

Leave a space between the number sign (#) and the beginning of your header text. Leave an empty line before and after your heading.

```
# Heading level 1

## Heading level 2

### Heading level 3

#### Heading level 4

##### Heading level 5

###### Heading level 6
```

# Heading level 1

## Heading level 2

### Heading level 3

#### Heading level 4

##### Heading level 5

###### Heading level 6



## Paragraphs

To create paragraphs, use a blank line to separate one or more lines of text. Multiline paragraphs will be joined by a space

```
This is the first paragraph.
This is the continuation of the first paragraph

This is the second paragraph.
```

This is the first paragraph.
This is the continuation of the first paragraph

This is the second paragraph.

## Bold and Italic 

Wrap your text with `*` for italic, `**` for bold, and `***` for both italic and bold 

```
This text is *italic*, this text is **bold**, this text is ***both***
```

This text is *italic*, this text is **bold**, this text is ***both***

## Links

Enclose the link text in brackets followed by the URL in parentheses.

```
I love to follow [Tecelli's Blog](https://blog.akintug.com).
```

I love to follow [Tecelli's Blog](https://blog.akintug.com).

## Images

Enclose the alt text in brackets followed by the URL in parentheses, similar to a link but prepended with a "!".

```
![Cover image for Flappy Alien showing an alien with wings passing between two green striped pillars.](https://blog.akintug.com/assets/images/flappyalien/FlappyGL%20Cover.png)
```

![Cover image for Flappy Alien showing an alien with wings passing between two green striped pillars.](https://blog.akintug.com/assets/images/flappyalien/FlappyGL%20Cover.png)