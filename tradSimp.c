#include "tradSimp.h"

char *han2pin(const char *input_utf8){
	UErrorCode status = U_ZERO_ERROR;
	const char* trans_id = "Han-Latin"; 
	
	// Convert the ID to ICU's internal UTF-16 format (UChar)
	UChar id[100];
	u_charsToUChars(trans_id, id, strlen(trans_id) + 1);
	
	// Open the transliterator
	UTransliterator* trans = utrans_openU(id, -1, UTRANS_FORWARD, NULL, -1, NULL, &status);
	if(U_FAILURE(status)){
		printf("Failed to open ICU transliterator: %s\n", u_errorName(status));
		exit(1);
	}

	// 1. Convert input UTF-8 string to ICU's UChar (UTF-16)
	UChar text[256];
	int32_t text_len = 0;
	u_strFromUTF8(text, 256, &text_len, input_utf8, -1, &status);
	if(U_FAILURE(status)){
		printf("Error converting UTF-8 to UChar: %s\n", u_errorName(status));
		utrans_close(trans);
		exit(1);
	}

	// 2. Perform the transliteration in-place
	int32_t limit = text_len;
	utrans_transUChars(trans, text, NULL, 256, 0, &limit, &status);
	if(U_FAILURE(status)){
		printf("Error during transliteration: %s\n", u_errorName(status));
		utrans_close(trans);
		exit(1);
	}

	// 3. Convert the result back to standard UTF-8 for printing
	static char output_utf8[1024];
	u_strToUTF8(output_utf8, 1024, NULL, text, limit, &status);
	if(U_FAILURE(status)){
		printf("Error converting UChar back to UTF-8: %s\n", u_errorName(status));
		utrans_close(trans);
		exit(1);
	}
	
	utrans_close(trans);
	return output_utf8;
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
