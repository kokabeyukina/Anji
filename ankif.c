#include "ankif.h"
#include <stdio.h>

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

bool is_hanzi(wchar_t c){
	return (c >= 0x3400 && c <= 0x4DBF) ||
		   (c >= 0x4E00 && c <= 0x9FFF) || 
		   (c >= 0x20000 && c <= 0x2A6DF);
}

bool is_punctuation(wchar_t c){
	return c == L' '  || c == L'　' || c == L'\t' || c == L'\n' ||
           c == L'、' || c == L'，' || c == L','  || 
           c == L'.'  || c == L'。' || c == L'？' || c == L'!'  || 
           c == L'（' || c == L'）' || c == L'「' || c == L'」' ||  
		   c == L'('  || c == L')'  || c == L'【' || c == L'】' || 
		   c == L'<'  || c == L'>'  || c == L'{'  || c == L'}'  || 
		   c == L'['  || c == L']'  || c == L'"'  || c == L'\'' || 
		   c == L'‘'  || c == L'’'  || c == L'“'  || c == L'”'  || 
		   c == L'《' || c == L'》' || c == L'—'  || c == L'-';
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
    printf("%s", pinyin);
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
	int py_count = 0;
	size_t i = 0;
	while(wpinyin[i] != L'\0'){
		// Skip separators/punctuation
		while(wpinyin[i] != L'\0' && (is_punctuation(wpinyin[i]) || iswdigit(wpinyin[i]))) i++;

		if(wpinyin[i] == L'\0') break;

		// Collect continuous characters as a token (pinyin syllables or words)
		size_t start = i;
		while(wpinyin[i] != L'\0' && !is_punctuation(wpinyin[i]) && !iswdigit(wpinyin[i])) i++;

		size_t len = i - start;
		wchar_t *token = malloc((len + 1) * sizeof(wchar_t));
		wcsncpy(token, &wpinyin[start], len);
		token[len] = L'\0';
		py_tokens[py_count++] = token;
	}

	// Allocate output buffer
	size_t out_max = (wsent_len + wpy_len) * 30 + 1024;
	wchar_t *w_out = calloc(out_max, sizeof(wchar_t));

	// Iterate through the sentence: Hanzi characters get matched with pinyin tokens one-by-one.
	// Non-hanzi elements (like "Test", spaces, and punctuation) are parsed out and matched/skipped 
	// if they match foreign words or structural elements found in the pinyin string.
	int py_idx = 0;
	size_t s_idx = 0;
	while(s_idx < wsent_len){
		wchar_t c = wsentence[s_idx];

		if(is_hanzi(c)){
			if(py_idx < py_count){
				wchar_t temp[128];
				swprintf(temp, 128, L"<ruby class=tone%d>%lc<rt>%ls</rt></ruby>", get_pytone_wstr(py_tokens[py_idx]), c, py_tokens[py_idx]);
				wcscat(w_out, temp);
				py_idx++;
			}else{
				wchar_t temp[32];
				swprintf(temp, 32, L"<ruby>%lc</ruby>", c);
				wcscat(w_out, temp);
			}
			s_idx++;
		}else if(is_punctuation(c) || iswdigit(wsentence[s_idx])){
			wchar_t temp[2] = {c};
			wcscat(w_out, temp);
			s_idx++;
		}else{
			// Check if this non-hanzi stretch forms a non-hanzi word present in pinyin tokens
			size_t nh_start = s_idx;
			while(s_idx < wsent_len && !is_hanzi(wsentence[s_idx]) && !is_punctuation(wsentence[s_idx]) && !iswdigit(wsentence[s_idx])){
				s_idx++;
			}
			size_t nh_len = s_idx - nh_start;
			wchar_t *nh_str = malloc((nh_len + 1) * sizeof(wchar_t));
			wcsncpy(nh_str, &wsentence[nh_start], nh_len);
			nh_str[nh_len] = L'\0';

			// If it's pure whitespace/punctuation, just append it directly
			// If it's a word like "Test", check if it matches the current pinyin token stream slot
			int matched_foreign = 0;
			if(nh_len > 0){
				// Check if sub_str matches a token in pinyin
				if(py_idx < py_count && wcscmp(py_tokens[py_idx], nh_str) == 0){
					wcscat(w_out, nh_str);
					py_idx++;
					matched_foreign = 1;
				}
			}
			if(!matched_foreign){
				wcscat(w_out, nh_str);
			}

			free(nh_str);
		}
	}

	// Convert result back to UTF-8
	size_t utf8_len = wcstombs(NULL, w_out, 0);
	char *result = malloc(utf8_len + 1);
	wcstombs(result, w_out, utf8_len + 1);

	// Cleanup
	free(wsentence);
	free(wpinyin);
	for(int k = 0; k < py_count; k++){
		free(py_tokens[k]);
	}
	free(py_tokens);
	free(w_out);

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

    char *entrans_buf = NULL;//zh2enshtrans(simp);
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
