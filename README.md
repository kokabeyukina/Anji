# Anji

A simple string formatter made in C. It takes a series of Chinese sentences
and returns each of those in Anki import format.

## Usage

### Input

The sentences can be passed one by one in the command line or a file stream can
be passed using `< [file]`. The sentences in the file must be divided by a new
line. If both, command line arguments and file stream, are passed, the line
arguments shall be ignored. The sentences can be in either simplified or
traditional Chinese. The current version does not support any type of flags.

### Output

The output is normally simply drawn to the screen as any other CLI program, so
it can be redirected to another program using `|` or logged into a file using
`> [file]`. Since this program is meant for Anki importing, it is strongly
recommended to log the output into a `.txt` file.\
The format of the output should look like `[Simplified]|[Traditional]|[English]`.
The Simplified and Traditional fields contain the original sentence where each
*hanzi* is inside a `<ruby>` tag with its pinyin inside a `<rt>` tag. Each *hanzi*
also has a class for its tone: `class=tone0` for neutral tone, `class=tone1` for
the 1st tone, and so on. If the sentence is ambiguous (being the same both in
simplified and traditional), the Traditional field shall be an empty string.
Finally, the English field is just the English translation of the sentence.

### Examples

#### Inputs

```bash
./anji "这就是一个例句。" "这也是另一个例句。"
```

```bash
./anji < in.txt > out.txt
```

#### Outputs
<!-- markdownlint-disable MD013 -->
```txt
<ruby class=tone4>这<rt>zhè</rt></ruby><ruby class=tone4>就<rt>jiù</rt></ruby><ruby class=tone4>是<rt>shì</rt></ruby><ruby class=tone1>一<rt>yī</rt></ruby><ruby class=tone4>个<rt>gè</rt></ruby><ruby class=tone4>例<rt>lì</rt></ruby><ruby class=tone4>句<rt>jù</rt></ruby>。|<ruby class=tone4>這<rt>zhè</rt></ruby><ruby class=tone4>就<rt>jiù</rt></ruby><ruby class=tone4>是<rt>shì</rt></ruby><ruby class=tone1>一<rt>yī</rt></ruby><ruby class=tone4>個<rt>gè</rt></ruby><ruby class=tone4>例<rt>lì</rt></ruby><ruby class=tone4>句<rt>jù</rt></ruby>。|This is an example sentence.
```
<!-- markdownlint-enable MD013 -->

## Compatibility

The use of tools like [Make](https://www.gnu.org/software/make/) and
[Translate-shell](https://github.com/soimort/translate-shell) makes this version
only immediately compatible with Linux systems. Functions like `isatty` also make
this cross-system compatibility harder, although it can be easily managed on
some future version with some macro definitions. Opencc and Unicode libraries
should be installed too.
