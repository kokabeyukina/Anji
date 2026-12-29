# Anji

A CLI string formatter written in C that converts Chinese sentences into
[Anki](https://apps.ankiweb.net/) import formatted lines.

## Usage

### Input

Sentences can be provided in three ways; and all three can be combined:
<!-- markdownlint-disable MD013 -->
* **Arguments:** Pass sentences directly on the command line (`anji "sentence 1" "sentence 2"`).
* **Input file:** Pass a newline-delimited file with `--in` (`anji --in=file.txt`).
* **Standard input:** Pipe or redirect text into the program (`anji < file.txt` or `command | anji`).
<!-- markdownlint-enable MD013 -->
The sentences contained in the files must be divided by a new line.
The sentences can be in either simplified or traditional Chinese.

### Output

By default, output is written to `stdout` so you can pipe it to another command
or redirect it to a file (`> out.txt`). Logging to a `.txt` file is recommended
for importing into Anki.

If you specify `--out`, results are written to that file instead of `stdout`,
unless you also pass `-p` to force printing to `stdout`.

Each output line uses pipe-separated fields:

```text
[Simplified]|[Traditional]|[English]
```

* **Simplified & Traditional:** Each *hanzi* character is wrapped in a `<ruby>`
    tag with its pinyin in `<rt>` and a tone class (`tone0` for neutral,
    `tone1`-`tone4` for tones 1-4). If a sentence is identical in both scripts,
    the Traditional field is left empty.
* **English:** The English translation of the sentence.

### Flags
<!-- markdownlint-disable MD013 -->
| Flag    | Example             | Description                                                                                          |
| ------- | ------------------- | ---------------------------------------------------------------------------------------------------- |
| `-h`    | `anji -h`           | Prints basic usage information and exits.                                                            |
| `--in`  | `--in=infile.txt`   | Reads sentences from the specified file; Defaults to `--in=in.txt` if passed as `--in` or `--in=`.   |
| `--out` | `--out=outfile.txt` | Writes output to the specified file; Defaults to `--out=out.txt` if passed as `--out` or `--out=`.   |
| `-p`    | `anji --out -p`     | Forces printing to stdout even if `--out` is set.                                                    |
<!-- markdownlint-enable MD013 -->

### Examples

#### Inputs

```bash
./anji --out -p "这就是一个例句。" "大象爬上了山"
```

```bash
cat in.txt | ./anji > out.txt
```

#### Outputs
<!-- markdownlint-disable MD013 -->
```txt
<ruby class=tone4>这<rt>zhè</rt></ruby><ruby class=tone4>就<rt>jiù</rt></ruby><ruby class=tone4>是<rt>shì</rt></ruby><ruby class=tone1>一<rt>yī</rt></ruby><ruby class=tone4>个<rt>gè</rt></ruby><ruby class=tone4>例<rt>lì</rt></ruby><ruby class=tone4>句<rt>jù</rt></ruby>。|<ruby class=tone4>這<rt>zhè</rt></ruby><ruby class=tone4>就<rt>jiù</rt></ruby><ruby class=tone4>是<rt>shì</rt></ruby><ruby class=tone1>一<rt>yī</rt></ruby><ruby class=tone4>個<rt>gè</rt></ruby><ruby class=tone4>例<rt>lì</rt></ruby><ruby class=tone4>句<rt>jù</rt></ruby>。|This is an example sentence.
<ruby class=tone4>大<rt>dà</rt></ruby><ruby class=tone4>象<rt>xiàng</rt></ruby><ruby class=tone2>爬<rt>pá</rt></ruby><ruby class=tone4>上<rt>shàng</rt></ruby><ruby class=tone0>了<rt>le</rt></ruby><ruby class=tone1>山<rt>shān</rt></ruby>||The elephant climbed up the mountain
```
<!-- markdownlint-enable MD013 -->

## Compatibility

The current version targets Linux systems due to its reliance on
[Make](https://www.gnu.org/software/make/), [Translate-shell](https://github.com/soimort/translate-shell)
and POSIX calls such as `isatty` (which can be guarded with preprocessor macros
in future versions).

### Dependencies

* **Opencc** (for Simplified/Traditional conversion)
* **Unicode** libraries
