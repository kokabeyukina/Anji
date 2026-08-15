#include "rubyFormat.h"

// Check if a character is general punctuation or whitespace
int is_general_punctuation(unsigned char c){
    return isspace(c) || ispunct(c);
}

// Check if a UTF-8 character is full-width Chinese punctuation
int is_fullwidth_punctuation(const char* s, int len){
    if(len == 3){
        unsigned char b1 = (unsigned char)s[0];
        unsigned char b2 = (unsigned char)s[1];
        if (b1 == 0xE3 && b2 == 0x80) return 1; // Ideographic space
        if (b1 == 0xEF && (b2 == 0xBC || b2 == 0xBD)) return 1; // Full-width forms
    }
    return 0;
}

// Clean pinyin token by stripping any non-alphabetic/non-diacritic leading/trailing clutter
void clean_pinyin_token(const char* src, char* dest, size_t dest_size){
    size_t j = 0;
    for(size_t i = 0; src[i] != '\0' && j < dest_size - 1; i++){
        unsigned char c = src[i];
        // Keep letters, hyphens, and pinyin diacritics, strip out surrounding punctuation/symbols
        if(isalnum(c) || c == '-' || c == '\'' || (c >= 0x80)){
            dest[j++] = c;
        }
    }
    dest[j] = '\0';
}

char* create_ruby_text(const char* chinese, const char* pinyin){
    if(!chinese || !pinyin) return NULL;

    size_t max_len = strlen(chinese) * 64 + 256;
    char* result = (char*)malloc(max_len);
    if(!result) return NULL;
    result[0] = '\0';

    char* pinyin_copy = strdup(pinyin);
    if(!pinyin_copy) {
        free(result);
        return NULL;
    }

    char* token = strtok(pinyin_copy, " ");
    const char* p_hanzi = chinese;

    while(*p_hanzi != '\0'){
        int char_len = utf8_char_len((unsigned char)*p_hanzi);
        char char_buf[5] = {0};
        
        if(char_len > 0 && char_len < 5){
            memcpy(char_buf, p_hanzi, char_len);
            char_buf[char_len] = '\0';
        }else{
            char_len = 1;
            char_buf[0] = *p_hanzi;
        }

        // 1. Handle ASCII words/letters (like 'k-pop') or numbers if they appear in text
        if(char_len == 1 && (isalnum((unsigned char)char_buf[0]) || char_buf[0] == '-')){
            // Accumulate the whole English/ASCII word block
            char word_buf[128] = {0};
            size_t w_len = 0;
            
            while(*p_hanzi != '\0'){
                int l = utf8_char_len((unsigned char)*p_hanzi);
                if(l == 1 && (isalnum((unsigned char)*p_hanzi) || *p_hanzi == '-' || *p_hanzi == '_')){
                    if(w_len < sizeof(word_buf) - 1){
                        word_buf[w_len++] = *p_hanzi;
                    }
                    p_hanzi += l;
                }else{
                    break;
                }
            }
            word_buf[w_len] = '\0';
            // Print English words raw without ruby tags
            strcat(result, word_buf);
            continue; // Skip the standard pointer advancement at the end of loop
        }

        // 2. Handle Punctuation
        if((char_len == 1 && is_general_punctuation((unsigned char)char_buf[0])) || is_fullwidth_punctuation(char_buf, char_len)){
            strcat(result, char_buf);
        }else{
            // 3. Handle Standard Chinese Hanzi
            char clean_token[64] = {0};
            if(token){
                clean_pinyin_token(token, clean_token, sizeof(clean_token));
                token = strtok(NULL, " ");
            }

            char temp[128];
            snprintf(temp, sizeof(temp), "<ruby>%s<rt>%s</rt></ruby>", char_buf, clean_token);
            strcat(result, temp);
        }

        p_hanzi += char_len;
    }

    free(pinyin_copy);
    return result;
}

/*int main(){
    const char* chinese = "你喜欢k-pop吗？我太喜欢。";
    const char* pinyin = "nǐ xǐ huān k-pop ma? wǒ tài xǐ huān.";
	char ch[] = "这";
	printf("binary of %s is ", ch);
	for (size_t i = 0; i < strlen(ch); i++) {
        printf("%02X ", (unsigned char)ch[i]);
    }
	printf("\n");
    char* ruby_html = create_ruby_text(chinese, pinyin);
    if (ruby_html) {
        printf("%s\n", ruby_html);
        free(ruby_html);
    }

    return 0;
}*/
