#include "sthanzi.h"

char *get_pinyin(const char *sentence){
    if(!sentence){
        fprintf(stderr, "\033[31m[get_pinyin] `sentence` is NULL\n\033[0m");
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
        fprintf(stderr, "\033[31m[get_pinyin] Failed to open ICU transliterator: %s\n\033[0m", u_errorName(status));
        trans = NULL;
        return NULL;
    }

    // 1. Query required size for UTF-16 upinyin conversion
    int32_t upinyin_len = 0;
    u_strFromUTF8(NULL, 0, &upinyin_len, sentence, -1, &status);
    if(status == U_BUFFER_OVERFLOW_ERROR) 
        status = U_ZERO_ERROR;
    if(U_FAILURE(status) || upinyin_len < 0){
        fprintf(stderr, "\033[31m[get_pinyin] Failed measuring UTF-8 input: %s\n\033[0m", u_errorName(status));
        goto cleanup;
    }

    // Allocate buffer with extra room for potential expansion during transliteration
    int32_t upinyin_capacity = upinyin_len * 6 + 10;
    upinyin = malloc((size_t)upinyin_capacity * sizeof(UChar));
    if(!upinyin){
        fprintf(stderr, "\033[31m[get_pinyin] `upinyin` memory allocation failed\n\033[0m");
        goto cleanup;
    }

    u_strFromUTF8(upinyin, upinyin_capacity, &upinyin_len, sentence, -1, &status);
    if(U_FAILURE(status)){
        fprintf(stderr, "\033[31m[get_pinyin] Error converting UTF-8 to UChar: %s\n\033[0m", u_errorName(status));
        goto cleanup;
    }

    // 2. Performs the transliteration in-place
    int32_t limit = upinyin_len;
    utrans_transUChars(trans, upinyin, &upinyin_len, upinyin_capacity, 0, &limit, &status);
    if(U_FAILURE(status) || limit < 0){
        fprintf(stderr, "\033[31m[get_pinyin] Error during transliteration: %s\n\033[0m", u_errorName(status));
        goto cleanup;
    }

    // 3. Query required size for back-conversion to UTF-8
    int32_t pinyin_len = 0;
    u_strToUTF8(NULL, 0, &pinyin_len, upinyin, limit, &status);
    if(status == U_BUFFER_OVERFLOW_ERROR) 
        status = U_ZERO_ERROR;
    if(U_FAILURE(status) || pinyin_len < 0){
        fprintf(stderr, "\033[31m[get_pinyin] Failed measuring UTF-8 output: %s\n\033[0m", u_errorName(status));
        goto cleanup;
    }

    pinyin = malloc(pinyin_len + 1);
    if(!pinyin){
        fprintf(stderr, "\033[31m[get_pinyin] `pinyin` memory allocation failed\n\033[0m");
        goto cleanup;
    }

    u_strToUTF8(pinyin, pinyin_len + 1, NULL, upinyin, limit, &status);
    if(U_FAILURE(status)){
        fprintf(stderr, "\033[31m[get_pinyin] Error converting UChar back to UTF-8: %s\n\033[0m", u_errorName(status));
        free(pinyin);
        pinyin = NULL;
        goto cleanup;
    }
    
cleanup:
    free(upinyin);
    if(trans) utrans_close(trans);
    
    return pinyin; // Caller must free
}

int st_convert(const char *original, char **simp_out, char **trad_out){
    if(!original || !simp_out || !trad_out){
        fprintf(stderr, 
                "\033[31m[st_convert] Invalid NULL argument (original=%p, simp_out=%p, trad_out=%p)\n\033[0m",
                (const void *)original, (void *)simp_out, (void *)trad_out);
        return 1;
    }

	*simp_out = NULL;
	*trad_out = NULL;

    int rc = 1;
    
	opencc_t t2s_converter = (opencc_t)-1;
	opencc_t s2t_converter = (opencc_t)-1;
    char *s2t_converted = NULL;
    char *t2s_converted = NULL;

	s2t_converter = opencc_open("s2t.json");
	if(s2t_converter == (opencc_t)-1){
        fprintf(stderr, "\033[31m[st_convert] `opencc_open` failed creating a s2t converter: %s\n\033[0m", opencc_error());
        goto cleanup;
    }

	s2t_converted = opencc_convert_utf8(s2t_converter, original, strlen(original));
	if(!s2t_converted){
        fprintf(stderr, "\033[31m[st_convert] `opencc_convert_utf8` failed (s2t): %s\n\033[0m", opencc_error());
        goto cleanup;
	}

	bool is_simp = (strcmp(original, s2t_converted) != 0);
	
    if(!is_simp){
        t2s_converter = opencc_open("t2s.json");
        if(t2s_converter == (opencc_t)-1){
            fprintf(stderr, "\033[31m[st_convert] `opencc_open` failed creating a t2s converter: %s\n\033[0m", opencc_error());
            goto cleanup;
        }

        t2s_converted = opencc_convert_utf8(t2s_converter, original, strlen(original));
        if(!t2s_converted){
            fprintf(stderr, "\033[31m[st_convert] `opencc_convert_utf8` (t2s): %s\n\033[0m", opencc_error());
            goto cleanup;
        }
    }

    *simp_out = strdup(original);
    if(!*simp_out){
        fprintf(stderr, "\033[31m[st_convert] `strdup` failed while copying `original`\n\033[0m");
        goto cleanup;
    }

    if(is_simp){
        *trad_out = strdup(s2t_converted);
        if(!*trad_out){
            fprintf(stderr, "\033[31m[st_convert] `strdup` failed while copying `s2t_converted`\n\033[0m");
            goto cleanup;
        }

    }else if(strcmp(s2t_converted, t2s_converted) != 0){
        *trad_out = *simp_out;
        *simp_out = strdup(t2s_converted);
        if(!*simp_out){
            fprintf(stderr, "\033[31m[st_convert] `strdup` failed while copying `t2s_converted`\n\033[0m");
            goto cleanup;
        }
    }

    rc = 0;

cleanup:
    if(s2t_converted) opencc_convert_utf8_free(s2t_converted);
    if(t2s_converted) opencc_convert_utf8_free(t2s_converted);
	if(s2t_converter != NULL && s2t_converter != (opencc_t)-1) opencc_close(s2t_converter);
    if(t2s_converter != NULL && t2s_converter != (opencc_t)-1) opencc_close(t2s_converter);
    if(rc){
        free(*simp_out);
        free(*trad_out);
        *simp_out = NULL;
        *trad_out = NULL;
    }
    return rc;
}
