#include "ankif.h"
#include <stddef.h>
#include <stdlib.h>
#include <wchar.h>

// This functions is automatically called before main() to set up the locale.
// Warning: GCC/Clang exclusive!
__attribute__((constructor)) static void init_ankif_locale(void){
#ifdef _WIN32
    if(!setlocale(LC_ALL, ".UTF8") && !setlocale(LC_ALL, ".65001")){
        setlocale(LC_ALL, "");
    }
#else
    if(!setlocale(LC_ALL, "")){
        setlocale(LC_ALL, "C.UTF-8");
    }
#endif
}

bool is_whanzi(const wchar_t c){
	return (c >= 0x3400 && c <= 0x4DBF) ||
		   (c >= 0x4E00 && c <= 0x9FFF) || 
		   (c >= 0x20000 && c <= 0x2A6DF);
}

bool is_validpywc(const wchar_t c){
    return (c >= 0x0061 && c <= 0x007A) || (c >= 0x0041 && c <= 0x005A) ||
		c == L'ā' || c == L'ē' || c == L'ī' || c == L'ō' || c == L'ū' || c == L'ǖ' ||
		c == L'Ā' || c == L'Ē' || c == L'Ī' || c == L'Ō' || c == L'Ū' || c == L'Ǖ' ||
		c == L'á' || c == L'é' || c == L'í' || c == L'ó' || c == L'ú' || c == L'ǘ' ||
		c == L'Á' || c == L'É' || c == L'Í' || c == L'Ó' || c == L'Ú' || c == L'Ǘ' ||
		c == L'ǎ' || c == L'ě' || c == L'ǐ' || c == L'ǒ' || c == L'ǔ' || c == L'ǚ' ||
		c == L'Ǎ' || c == L'Ě' || c == L'Ǐ' || c == L'Ǒ' || c == L'Ǔ' || c == L'Ǚ' ||
		c == L'à' || c == L'è' || c == L'ì' || c == L'ò' || c == L'ù' || c == L'ǜ' ||
		c == L'À' || c == L'È' || c == L'Ì' || c == L'Ò' || c == L'Ù' || c == L'Ǜ' ||
                                                                         c == L'ü' ||
                                                                         c == L'Ü';
}

int get_pytone_wc(const wchar_t c){
	switch(c){
		// 1st Tone
		case L'ā': case L'ē': case L'ī': case L'ō': case L'ū': case L'ǖ':
		case L'Ā': case L'Ē': case L'Ī': case L'Ō': case L'Ū': case L'Ǖ':
			return 1;
			
		// 2nd Tone
		case L'á': case L'é': case L'í': case L'ó': case L'ú': case L'ǘ':
		case L'Á': case L'É': case L'Í': case L'Ó': case L'Ú': case L'Ǘ':
			return 2;
			
		// 3rd Tone
		case L'ǎ': case L'ě': case L'ǐ': case L'ǒ': case L'ǔ': case L'ǚ':
		case L'Ǎ': case L'Ě': case L'Ǐ': case L'Ǒ': case L'Ǔ': case L'Ǚ':
			return 3;
			
		// 4th Tone
		case L'à': case L'è': case L'ì': case L'ò': case L'ù': case L'ǜ':
		case L'À': case L'È': case L'Ì': case L'Ò': case L'Ù': case L'Ǜ':
			return 4;
	}
    // Neutral Tone
	return 0;
}

int get_pytone_wstr(const wchar_t *syllable){
    if(!syllable || syllable[0] == L'\0') return 0;

    // This algorithm simply returns the tone of the first non-neutral char 
    // that it finds and defaults to neutral if it doesnt. So if the syllable
    // has mutiple tone marked chars, it will just return the first one it finds.
    // And any other chars, even if not valid pinyin, will be ignored.
	int i = 0; 
	while(syllable[i] != L'\0'){
		int tone = get_pytone_wc(syllable[i++]);
		if(tone != 0) return tone;
	}
	return 0; // Fall back to neutral tone
}

char *sprint_rubyf(const char *sentence, const char *pinyin){
    if(!sentence || !pinyin){
        fprintf(stderr, "\033[31m[sprint_rubyf] NULL input pointer\n\033[0m");
        return NULL;
    }
    if(sentence[0] == '\0' || pinyin[0] == '\0'){
        char *copy = strdup(sentence);
        if(!copy)
            fprintf(stderr, "\033[31m[sprint_rubyf] `strdup` failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        return copy;
    }

    char *result = NULL;
    wchar_t *wsentence = NULL;
    wchar_t *wpinyin = NULL;
    wchar_t **py_tokens = NULL;
    wchar_t *woutput = NULL;

	// Convert UTF-8 sentence to wide characters
	size_t wsent_len = mbstowcs(NULL, sentence, 0); // Gets the number of wchars that will be written
	if(wsent_len == (size_t)-1){
        fprintf(stderr, "\033[31m[sprint_rubyf] Invalid UTF-8 in `sentence`: %s\n\033[0m", strerror(errno));
        goto cleanup;
    }
	wsentence = malloc((wsent_len + 1) * sizeof(wchar_t));
    if(!wsentence){
        fprintf(stderr, "\033[31m[sprint_rubyf] `wsentence` memory allocation failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        goto cleanup;
    }
    if(mbstowcs(wsentence, sentence, wsent_len + 1) == (size_t)-1){ // The same function as above, but this time writing a nonzero amount to a valid address.
        fprintf(stderr, "\033[31m[sprint_rubyf] Failed to convert `sentence` to wchar: %s\n\033[0m", strerror(errno));
        goto cleanup;
    }

	// Convert UTF-8 pinyin to wide characters
	size_t wpy_len = mbstowcs(NULL, pinyin, 0);
	if(wpy_len == (size_t)-1){
        fprintf(stderr, "\033[31m[sprint_rubyf] Invalid UTF-8 in `pinyin`: %s\n\033[0m", strerror(errno));
        goto cleanup;
	}
	wpinyin = malloc((wpy_len + 1) * sizeof(wchar_t));
    if(!wpinyin){
        fprintf(stderr, "\033[31m[sprint_rubyf] `wpinyin` memory allocation failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        goto cleanup;
    }
    if(mbstowcs(wpinyin, pinyin, wpy_len + 1) == (size_t)-1){
        fprintf(stderr, "\033[31m[sprint_rubyf] Failed to convert `pinyin` to wchar: %s\n\033[0m", strerror(errno));
        goto cleanup;
    }

	// Iterate through wpinyin collecting possible pinyin syllables as tokens.
    // Anything that is not made of valid pinyin char ('z', 'l', 'ā', 'ǚ', ...) gets ignored or set to '\0'.
	py_tokens = malloc((wpy_len + 1) * sizeof(wchar_t*));
    if(!py_tokens){
        fprintf(stderr, "\033[31m[sprint_rubyf] `py_tokens` memory allocation failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        goto cleanup;
    }
	int pytkn_count = 0;
	size_t i = 0;
	while(wpinyin[i] != L'\0'){
		// Skip non-pinyin chars.
		while(wpinyin[i] != L'\0' && !is_validpywc(wpinyin[i])) i++;
		if(wpinyin[i] == L'\0') break;

		// Collect continuous characters as a token.
		size_t start = i;
		while(is_validpywc(wpinyin[i])) i++;

		size_t len = i - start;
		wchar_t *token = &wpinyin[start];
		py_tokens[pytkn_count++] = token;
		if(wpinyin[i] == L'\0') break; // Breaks from loop if it already is the last char of wpinyin.
		token[len] = L'\0';
        i++;
	}

	// Allocate output buffer with really exagerated buffer size.
	size_t output_maxlen = (wsent_len + wpy_len) * 30 + 1024;
	woutput = calloc(output_maxlen, sizeof(wchar_t));
    if(!woutput){
        fprintf(stderr, "\033[31m[sprint_rubyf] `woutput` memory allocation failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        goto cleanup;
    }

	// Iterate through wsentence.
    // Hanzi characters get matched with pinyin tokens one-by-one.
	// If it finds a word in wsentence that could be mistaken for a pinyin syllable
    // in the token iterator, it checks if they are in fact the same and skip the token.
	size_t sent_i = 0;
	int pytkn_i = 0;
    size_t out_i = 0;
	while(sent_i < wsent_len){
		wchar_t c = wsentence[sent_i];

		if(is_whanzi(c)){
            // Worst case cenario: 
            // 33 hard coded ruby tag letters + 1 digit
            // + longest pinyin syllable possible (6) 
            // + 1 hanzi + 1 null char = 42
            wchar_t temp[64];
            int written = 0;
			if(pytkn_i < pytkn_count){
				written = swprintf(
                    temp, sizeof(temp) / sizeof(wchar_t), 
                    L"<ruby class=tone%d>%lc<rt>%ls</rt></ruby>", 
                    get_pytone_wstr(py_tokens[pytkn_i]), c, py_tokens[pytkn_i]
                );
				pytkn_i++;
			}else{
				written = swprintf(
                    temp, sizeof(temp) / sizeof(wchar_t), 
                    L"<ruby>%lc</ruby>", c
                );
			}
            if(written < 0){
                fprintf(stderr, "\033[31m[sprint_rubyf] `swprintf` failed on hanzi at index %zu\n\033[0m", sent_i);
                goto cleanup;
            }
            if(out_i + written >= output_maxlen){
                fprintf(stderr, "\033[31m[sprint_rubyf] Output buffer overflow\n\033[0m");
                goto cleanup;
            }
            // wcscat(woutput, temp);
            wmemcpy(woutput+out_i, temp, written);
            out_i += written;
            woutput[out_i] = L'\0';
			sent_i++;
		}else if(is_validpywc(c)){
			size_t nh_start = sent_i;
			while(sent_i < wsent_len && is_validpywc(wsentence[sent_i])) sent_i++;
			size_t nh_len = sent_i - nh_start;

            if(out_i + nh_len >= output_maxlen){
                fprintf(stderr, "\033[31m[sprint_rubyf] Output buffer overflow\n\033[0m");
                goto cleanup;
            }
            // wcsncat(woutput, &wsentence[nh_start], nh_len);
            wmemcpy(woutput+out_i, &wsentence[nh_start], nh_len);
            out_i += nh_len;
            woutput[out_i] = L'\0';

            if(pytkn_i < pytkn_count &&
               wcsncmp(py_tokens[pytkn_i], &wsentence[nh_start], nh_len) == 0)
                pytkn_i++;
		}else{
            if(out_i + 1 >= output_maxlen){
                fprintf(stderr, "\033[31m[sprint_rubyf] Output buffer overflow\n\033[0m");
                goto cleanup;
            }
			// wchar_t temp[2] = {c, L'\0'};
			// wcscat(woutput, temp);
            woutput[out_i++] = c;
            woutput[out_i] = L'\0';
			sent_i++;
		}
	}

	// Convert result back to UTF-8
	size_t utf8_len = wcstombs(NULL, woutput, 0);
	if(utf8_len == (size_t)-1){
        fprintf(stderr, "\033[31m[sprint_rubyf] Invalid wchar in `woutput`: %s\n\033[0m", strerror(errno));
        goto cleanup;
	}
	result = malloc((utf8_len + 1) * sizeof(char));
    if(!result){
        fprintf(stderr, "\033[31m[sprint_rubyf] `result` memory allocation failed: %s\n\033[0m", strerror(errno ? errno : ENOMEM));
        goto cleanup;
    }
	if(wcstombs(result, woutput, utf8_len + 1) == (size_t)-1){
        fprintf(stderr, "\033[31m[sprint_rubyf] Failed converting `woutput` to UTF-8: %s\n\033[0m", strerror(errno));
        free(result);
        result = NULL;
        goto cleanup;
    }

cleanup:
	free(wsentence);
	free(wpinyin);
	free(py_tokens);
	free(woutput);
	return result;
}

char *sprint_ankif(const char *sentence){
    // For test purposes
    // char *result2 = malloc(strlen(sentence) + 4);
    // sprintf(result2, "%s\n", sentence);
    // return result2;

    if(!sentence){
        fprintf(stderr, "\033[31m[sprint_ankif] `sentence` is NULL\n\033[0m");
        return NULL;
    }

    char *simp = NULL;
    char *trad = NULL;
    char *pinyin = NULL;
    char *rbsimp = NULL;
    char *rbtrad_buf = NULL;
    char *entrans_buf = NULL;
    char *result = NULL;

    if(st_convert(sentence, &simp, &trad) != 0){
        fprintf(stderr, "\033[31m[sprint_ankif] `st_convert` failed\n\033[0m");
        goto cleanup;
    }
    if(!simp){
        fprintf(stderr, "\033[31m[sprint_ankif] `st_convert` didn't set a simplified sentence\n\033[0m");
        goto cleanup;
    }

    pinyin = get_pinyin(simp);
    if(!pinyin){
        fprintf(stderr, "\033[31m[sprint_ankif] `get_pinyin` failed\n\033[0m");
        goto cleanup;
    }

    rbsimp = sprint_rubyf(simp, pinyin);
    if(!rbsimp){
        fprintf(stderr, "\033[31m[sprint_ankif] `sprint_rubyf` failed for simplified text\n\033[0m");
        goto cleanup;
    }

    char *rbtrad = "";
    if(trad){
        rbtrad_buf = sprint_rubyf(trad, pinyin);
        if(!rbtrad_buf){
            fprintf(stderr, "\033[31m[sprint_ankif] `sprint_rubyf` failed for traditional text\n\033[0m");
            goto cleanup;
        }
        rbtrad = rbtrad_buf;
    }

    entrans_buf = zh2enshtrans(simp);
    char *entrans = entrans_buf ? entrans_buf : "Error: Translation failed";
    size_t entrans_len = strlen(entrans);
    if(entrans_len > 0 && entrans[entrans_len-1] == '\n') entrans_len--;

    size_t out_len = strlen(rbsimp) + 1 + strlen(rbtrad) + 1 + entrans_len + 1 + 1;
    result = malloc(out_len * sizeof(char));
    if(!result){
        fprintf(stderr, "\033[31m[sprint_ankif] `result` memory allocation failed\n\033[0m");
        goto cleanup;
    }
    int written = snprintf(result, out_len, "%s|%s|%.*s\n", rbsimp, rbtrad, (int)entrans_len, entrans);
    if(written < 0 || (size_t)written >= out_len){
        fprintf(stderr, "\033[31m[sprint_ankif] `sprintf` failed or truncated\n\033[0m");
        free(result);
        result = NULL;
        goto cleanup;
    }

cleanup:
    free(entrans_buf);
    free(rbtrad_buf);
    free(rbsimp);
    free(pinyin);
    free(trad);
    free(simp);
    return result; // Caller must free
}
