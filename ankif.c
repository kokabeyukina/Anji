#include "ankif.h"
#include <stdio.h>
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

bool is_whanzi(wchar_t c){
	return (c >= 0x3400 && c <= 0x4DBF) ||
		   (c >= 0x4E00 && c <= 0x9FFF) || 
		   (c >= 0x20000 && c <= 0x2A6DF);
}

bool maybe_pywc(wchar_t c){
    return (c >= 0x0061 && c <= 0x007A) || (c >= 0x0041 && c <= 0x005A) ||
		c == L'ā' || c == L'ē' || c == L'ī' || c == L'ō' || c == L'ū' || c == L'ǖ' ||
		c == L'Ā' || c == L'Ē' || c == L'Ī' || c == L'Ō' || c == L'Ū' || c == L'Ǖ' ||
		c == L'á' || c == L'é' || c == L'í' || c == L'ó' || c == L'ú' || c == L'ǘ' ||
		c == L'Á' || c == L'É' || c == L'Í' || c == L'Ó' || c == L'Ú' || c == L'Ǘ' ||
		c == L'ǎ' || c == L'ě' || c == L'ǐ' || c == L'ǒ' || c == L'ǔ' || c == L'ǚ' ||
		c == L'Ǎ' || c == L'Ě' || c == L'Ǐ' || c == L'Ǒ' || c == L'Ǔ' || c == L'Ǚ' ||
		c == L'à' || c == L'è' || c == L'ì' || c == L'ò' || c == L'ù' || c == L'ǜ' ||
		c == L'À' || c == L'È' || c == L'Ì' || c == L'Ò' || c == L'Ù' || c == L'Ǜ' ||
                                                            c == L'ü' || c == L'Ü';
}

int get_pytone_wc(wchar_t c){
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
	int i = 0; 
	while(syllable[i] != L'\0'){
		int tone = get_pytone_wc(syllable[i++]);
		if(tone != 0) return tone;
	}
	return 0; // Fall back to neutral tone
}

char *sprint_rubyf(const char *sentence, const char *pinyin){
    if(!sentence || !pinyin) return NULL;

	// Convert UTF-8 sentence to wide characters
	size_t wsent_len = mbstowcs(NULL, sentence, 0); // Gets the number of wchars that will be written
	if(wsent_len == (size_t)-1)
        return NULL;
	wchar_t *wsentence = malloc((wsent_len + 1) * sizeof(wchar_t));
	mbstowcs(wsentence, sentence, wsent_len + 1); // The same function as above, but this time writing a nonzero amount to a valid address.

	// Convert UTF-8 pinyin to wide characters
	size_t wpy_len = mbstowcs(NULL, pinyin, 0);
	if(wpy_len == (size_t)-1){
		free(wsentence);
		return NULL;
	}
	wchar_t *wpinyin = malloc((wpy_len + 1) * sizeof(wchar_t));
	mbstowcs(wpinyin, pinyin, wpy_len + 1);

	// Extract all pinyin tokens (separated by whitespace, punctuation, etc., keeping valid pinyin syllables or words intact)
	wchar_t **py_tokens = malloc(wpy_len * sizeof(wchar_t*));
	int pytkn_count = 0;
	size_t i = 0;
	while(wpinyin[i] != L'\0'){
		// Skip separators/punctuation
		while(wpinyin[i] != L'\0' && !maybe_pywc(wpinyin[i])) i++;
		if(wpinyin[i] == L'\0') break;

		// Collect continuous characters as a token (pinyin syllables or words)
		size_t start = i;
		while(maybe_pywc(wpinyin[i])) i++;

		size_t len = i - start;
		wchar_t *token = &wpinyin[start];
		py_tokens[pytkn_count++] = token;
		if(wpinyin[i] == L'\0') break;
		token[len] = L'\0';
        i++;
	}

	// Allocate output buffer
	size_t output_maxlen = (wsent_len + wpy_len) * 30 + 1024;
	wchar_t *woutput = calloc(output_maxlen, sizeof(wchar_t));

	// Iterate through the sentence: Hanzi characters get matched with pinyin tokens one-by-one.
	// Non-hanzi elements (like "Test", spaces, and punctuation) are parsed out and matched/skipped 
	// if they match foreign words or structural elements found in the pinyin string.
	int pytkn_i = 0;
	size_t sent_i = 0;
	while(sent_i < wsent_len){
		wchar_t c = wsentence[sent_i];

		if(is_whanzi(c)){
			if(pytkn_i < pytkn_count){
				wchar_t temp[128];
				swprintf(temp, 128, L"<ruby class=tone%d>%lc<rt>%ls</rt></ruby>", get_pytone_wstr(py_tokens[pytkn_i]), c, py_tokens[pytkn_i]);
				wcscat(woutput, temp);
				pytkn_i++;
			}else{
				wchar_t temp[32];
				swprintf(temp, 32, L"<ruby>%lc</ruby>", c);
				wcscat(woutput, temp);
			}
			sent_i++;
		}else if(maybe_pywc(c)){
			// Check if this non-hanzi stretch forms a non-hanzi word present in pinyin tokens
			size_t nh_start = sent_i;
			while(sent_i < wsent_len && maybe_pywc(wsentence[sent_i])) sent_i++;
			size_t nh_len = sent_i - nh_start;

			// If it's pure whitespace/punctuation, just append it directly
			// If it's a word like "Test", check if it matches the current pinyin token stream slot
            // Check if sub_str matches a token in pinyin
            if(pytkn_i < pytkn_count && wcsncmp(py_tokens[pytkn_i], &wsentence[nh_start], nh_len) == 0){
                wcsncat(woutput, &wsentence[nh_start], nh_len);
                pytkn_i++;
            }
		}else{
			wchar_t temp[2] = { c };
			wcscat(woutput, temp);
			sent_i++;
		}
	}

	// Convert result back to UTF-8
	size_t utf8_len = wcstombs(NULL, woutput, 0);
	char *result = malloc((utf8_len + 1) * sizeof(char));
	wcstombs(result, woutput, utf8_len + 1);

	// Cleanup
	free(wsentence);
	free(wpinyin);
	free(py_tokens);
	free(woutput);

	return result;
}

char *sprint_ankif(char *sentence){
    // For test purposes
    // char *result2 = malloc(strlen(sentence) + 4);
    // sprintf(result2, "%s\n", sentence);
    // return result2;

    char *simp;
    char *trad;

    st_convert(sentence, &simp, &trad);

    char *pinyin = han2pin(simp);
    char *simpRuby = sprint_rubyf(simp, pinyin);
    char *tradRuby_buf = sprint_rubyf(trad, pinyin);
    char *tradRuby = trad ? tradRuby_buf : "";
    free(pinyin);

    char *entrans_buf = zh2enshtrans(simp);
    char *entrans = entrans_buf ? entrans_buf : "Error: Translation failed";
    if(entrans[strlen(entrans) - 1] == '\n') 
        entrans[strlen(entrans) - 1] = '\0'; // Avoid extra breaklines.

    char *result = malloc(strlen(simpRuby) + strlen(tradRuby) + strlen(entrans) + 4);
    sprintf(result, "%s|%s|%s\n", simpRuby, tradRuby, entrans);

    free(entrans_buf);
    free(tradRuby_buf);
    free(simpRuby);
    free(trad);
    free(simp);

    return result; // Caller must free
}
