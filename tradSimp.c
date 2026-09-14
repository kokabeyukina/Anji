#include "tradSimp.h"

char *han2pin(const char *input_utf8){
    UErrorCode status = U_ZERO_ERROR;
    const char* trans_id = "Han-Latin"; 
    
    // Converts the ID to ICU's internal UTF-16 format (UChar)
    UChar id[100];
    u_charsToUChars(trans_id, id, strlen(trans_id) + 1);
    
    // Opens the transliterator
    UTransliterator* trans = utrans_openU(id, -1, UTRANS_FORWARD, NULL, -1, NULL, &status);
    if(U_FAILURE(status)){
        printf("Failed to open ICU transliterator: %s\n", u_errorName(status));
        exit(1);
    }

    // 1. Query required size for UTF-16 text conversion
    int32_t text_len = 0;
    u_strFromUTF8(NULL, 0, &text_len, input_utf8, -1, &status);
    status = U_ZERO_ERROR; // Reset error from query overflow

    // Allocate buffer with extra room for potential expansion during transliteration
    int32_t text_capacity = text_len * 5 + 10;
    UChar *text = malloc(text_capacity * sizeof(UChar));
    if (!text) {
        printf("Memory allocation failed\n");
        utrans_close(trans);
        exit(1);
    }

    u_strFromUTF8(text, text_capacity, &text_len, input_utf8, -1, &status);
    if(U_FAILURE(status)){
        printf("Error converting UTF-8 to UChar: %s\n", u_errorName(status));
        free(text);
        utrans_close(trans);
        exit(1);
    }

    // 2. Performs the transliteration in-place
    int32_t limit = text_len;
    utrans_transUChars(trans, text, &text_len, text_capacity, 0, &limit, &status);
    if(U_FAILURE(status)){
        printf("Error during transliteration: %s\n", u_errorName(status));
        free(text);
        utrans_close(trans);
        exit(1);
    }

    // 3. Query required size for back-conversion to UTF-8
    int32_t utf8_len = 0;
    u_strToUTF8(NULL, 0, &utf8_len, text, limit, &status);
    status = U_ZERO_ERROR;

    char *output_utf8 = malloc(utf8_len + 1);
    if (!output_utf8) {
        printf("Memory allocation failed\n");
        free(text);
        utrans_close(trans);
        exit(1);
    }

    u_strToUTF8(output_utf8, utf8_len + 1, NULL, text, limit, &status);
    if(U_FAILURE(status)){
        printf("Error converting UChar back to UTF-8: %s\n", u_errorName(status));
        free(text);
        free(output_utf8);
        utrans_close(trans);
        exit(1);
    }
    
    // Cleanup temporary UChar buffer and transliterator
    free(text);
    utrans_close(trans);
    
    return output_utf8; // Remember to free() this pointer in the calling function
}

bool is_traditional(const char *str){
	opencc_t t2s = opencc_open("t2s.json");
	if(t2s == (opencc_t)-1) return false;

	char *converted = opencc_convert_utf8(t2s, str, strlen(str));
	bool different = false;
	if(converted){
		if(strcmp(str, converted) != 0) different = true;
		opencc_convert_utf8_free(converted);
	}
	opencc_close(t2s);
	return different;
}

void st_convert(const char *original, char **simplified, char **traditional){
	*simplified = strdup(original);
	*traditional = strdup(original);

	bool is_trad = is_traditional(original);
	
	opencc_t converter = opencc_open(is_trad ? "t2s.json" : "s2t.json");

	if(converter != (opencc_t)-1){
		char *converted = opencc_convert_utf8(converter, original, strlen(original));
		if(converted){
			if(strcmp(original, converted) != 0){
				if(is_trad){
					free(*simplified);
					*simplified = strdup(converted);
				}else{
					free(*traditional);
					*traditional = strdup(converted);
				}
			}else{
				free(*traditional);
				*traditional = strdup("");
			}
			opencc_convert_utf8_free(converted);
		}
		opencc_close(converter);
	}
}
