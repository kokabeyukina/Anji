#include "sthanzi.h"

char *get_pinyin(const char *sentence){
    if(!sentence){
        fprintf(stderr, "[get_pinyin] `sentence` is NULL\n");
        return NULL;
    }

    char *pinyin = NULL;
    UChar *upinyin = NULL;
    UTransliterator *trans = NULL;
    UErrorCode status = U_ZERO_ERROR;

    // Converts the ID to ICU's internal UTF-16 format (UChar)
    UChar id[100];
    const char *trans_id = "Han-Latin"; 
    u_charsToUChars(trans_id, id, (int32_t)strlen(trans_id) + 1);
    
    // Opens the transliterator
    trans = utrans_openU(id, -1, UTRANS_FORWARD, NULL, -1, NULL, &status);
    if(U_FAILURE(status)){
        fprintf(stderr, "[get_pinyin] Failed to open ICU transliterator: %s\n", u_errorName(status));
        trans = NULL;
        return NULL;
    }

    // 1. Query required size for UTF-16 upinyin conversion
    int32_t upinyin_len = 0;
    u_strFromUTF8(NULL, 0, &upinyin_len, sentence, -1, &status);
    if(status == U_BUFFER_OVERFLOW_ERROR) 
        status = U_ZERO_ERROR;
    if(U_FAILURE(status) || upinyin_len < 0){
        fprintf(stderr, "[get_pinyin] Failed measuring UTF-8 input: %s\n", u_errorName(status));
        goto cleanup;
    }

    // Allocate buffer with extra room for potential expansion during transliteration
    int32_t upinyin_capacity = upinyin_len * 6 + 10;
    upinyin = malloc((size_t)upinyin_capacity * sizeof(UChar));
    if(!upinyin){
        fprintf(stderr, "[get_pinyin] `upinyin` memory allocation failed\n");
        goto cleanup;
    }

    u_strFromUTF8(upinyin, upinyin_capacity, &upinyin_len, sentence, -1, &status);
    if(U_FAILURE(status)){
        fprintf(stderr, "[get_pinyin] Error converting UTF-8 to UChar: %s\n", u_errorName(status));
        goto cleanup;
    }

    // 2. Performs the transliteration in-place
    int32_t limit = upinyin_len;
    utrans_transUChars(trans, upinyin, &upinyin_len, upinyin_capacity, 0, &limit, &status);
    if(U_FAILURE(status) || limit < 0){
        fprintf(stderr, "[get_pinyin] Error during transliteration: %s\n", u_errorName(status));
        goto cleanup;
    }

    // 3. Query required size for back-conversion to UTF-8
    int32_t pinyin_len = 0;
    u_strToUTF8(NULL, 0, &pinyin_len, upinyin, limit, &status);
    if(status == U_BUFFER_OVERFLOW_ERROR) 
        status = U_ZERO_ERROR;
    if(U_FAILURE(status) || pinyin_len < 0){
        fprintf(stderr, "[get_pinyin] Failed measuring UTF-8 output: %s\n", u_errorName(status));
        goto cleanup;
    }

    pinyin = malloc(pinyin_len + 1);
    if(!pinyin){
        fprintf(stderr, "[get_pinyin] `pinyin` memory allocation failed\n");
        goto cleanup;
    }

    u_strToUTF8(pinyin, pinyin_len + 1, NULL, upinyin, limit, &status);
    if(U_FAILURE(status)){
        fprintf(stderr, "[get_pinyin] Error converting UChar back to UTF-8: %s\n", u_errorName(status));
        free(pinyin);
        pinyin = NULL;
        goto cleanup;
    }
    
cleanup:
    free(upinyin);
    if(trans) utrans_close(trans);
    
    return pinyin; // Caller must free
}

int is_traditional(const char *sentence){
    if(!sentence){
        fprintf(stderr, "[is_traditional] `sentence` is NULL\n");
        return -1;
    }

	opencc_t converter = opencc_open("t2s.json");
	if(converter == (opencc_t)-1){
        fprintf(stderr, "[is_traditional] opencc_open couldn't create a converter: %s\n", opencc_error());
        return -1;
    }

	char *converted = opencc_convert_utf8(converter, sentence, strlen(sentence));
	if(!converted){
        fprintf(stderr, "[is_traditional] opencc_convert_utf8 couldn't convert the sentence: %s\n", opencc_error());
        opencc_close(converter);
        return -1;
	}

	bool different = (strcmp(sentence, converted) != 0) ? 1 : 0;

    opencc_convert_utf8_free(converted);
	opencc_close(converter);
	return different;
}

int st_convert(const char *original, char **simp_out, char **trad_out){
    if(!original){
        fprintf(stderr, "[st_convert] `original` is NULL\n");
        return 1;
    }

	*simp_out = strdup(original);
	*trad_out = strdup(original);

	int is_trad = is_traditional(original);
    if(is_trad == -1){
        fprintf(stderr, "[st_convert] `is_traditional` encountered an error\n");
        free(*simp_out);
        free(*trad_out);
        return 1;
    }
	
	opencc_t converter = opencc_open(is_trad ? "t2s.json" : "s2t.json");
	if(converter == (opencc_t)-1){
        fprintf(stderr, "[st_convert] `opencc_open` couldn't create a converter: %s\n", opencc_error());
        free(*simp_out);
        free(*trad_out);
        return 1;
    }

    char *converted = opencc_convert_utf8(converter, original, strlen(original));
    if(!converted){
        fprintf(stderr, "[st_convert] `opencc_convert_utf8` couldn't convert the sentence: %s\n", opencc_error());
        free(*simp_out);
        free(*trad_out);
        opencc_close(converter);
        return 1;
    }

    if(strcmp(original, converted) == 0){
        free(*trad_out);
        *trad_out = NULL;
    }else if(is_trad){
        free(*simp_out);
        *simp_out = strdup(converted);
    }else{
        free(*trad_out);
        *trad_out = strdup(converted);
    }

    opencc_convert_utf8_free(converted);
    opencc_close(converter);
    return 0;
}
