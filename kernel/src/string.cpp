#include "string.h"
#include <stddef.h>

size_t strlen(const char *s) {
    size_t n = 0;
    while (s[n] != '\0') n++;
    return n;
}

int find(char *text, char searched_char){
    int end_position = strlen(text);
    int posistion_of_char = 0;
    char *current_char;
    for(int i = 0; i < end_position; i++){
        current_char = &text[i];
        if(*current_char == searched_char){
            posistion_of_char = i;
            return posistion_of_char;
        }
    }
    return -1;
}

int stoi(char *text){
    int current_int = 0;
    int end_value = 0;
    char current_char;
    int end_position = strlen(text);
    int i = 0;
    int is_negativ = 0;

    current_char = text[i];
    if(current_char == '-'){
        i += 1;
        is_negativ = 1;
    }

    for(; i < end_position; i++){
        end_value = end_value * 10;
        current_char = text[i];
        current_int = current_char - '0';
        if(current_int < 0 || current_int > 9) break;
        end_value = end_value + current_int;
    }
    if(is_negativ) return end_value * -1;
    return end_value;
}

char* substr(char *text, int start_position){
    char* start_substr = NULL;
    if(strlen(text) <= start_position) return start_substr;
    start_substr = &text[start_position];
    return start_substr;
}

void strcpy(char *dest, const char *src){
    int i = 0;
    while(true){
        dest[i] = src[i];
        if(src[i] == '\0') break;
        i++;
    }
}

int strcmp(const char *a, const char *b){
    while (*a != '\0' && *a == *b) { a++; b++; }
    return (unsigned char)*a - (unsigned char)*b;
}

void strcat(char *dest, const char *src){
    int i = 0;
    int j = 0;
    while(dest[i] != '\0') {i++;}
    while (true){
        dest[i] = src[j];
        if(src[j] == '\0') break;
        i++;
        j++;
    }
    
}

class String
{
  
  public:
    String(unsigned int size = 0) : txt(new char[size + 1]) {
      txt[0] = '\0';
    }
    
    String(const String &orig) : txt(new char[strlen(orig.txt) + 1]) {
      strcpy(txt, orig.txt);
    }
  
    String(const char *str) : txt(new char[strlen(str) + 1]) {
      strcpy(txt, str);
    }
    
    ~String() {
      delete [] txt;
    }
    
    String operator+(const String &b) const;
    bool operator==(const String &b) const;
    bool operator<(const String &b) const;
    bool operator!() const;
    String &operator=(const String &b);
    String &operator+=(const String &b);
    char *get_char_ptr();
    
  private:
    char *txt;
};

String String::operator+(const String &b) const
{
  String result(strlen(txt) + strlen(b.txt));
  strcpy(result.txt, txt);
  char *end_of_result_string = result.txt + strlen(txt);
  strcpy(end_of_result_string, b.txt);
  return result;
}

bool String::operator==(const String &b) const
{
  return (strcmp(txt, b.txt) == 0);
}

bool String::operator<(const String &b) const
{
  return (strcmp(txt, b.txt) < 0);
}

bool String::operator!() const
{
  return (txt[0] == '\0');
}

String &String::operator=(const String &b)
{
  if (this != &b) {
    delete [] txt;
    txt = new char[strlen(b.txt) + 1];
    strcpy(txt, b.txt);
  }
  return *this;
}

String &String::operator+=(const String &b)
{
  char *newtxt = new char[strlen(txt) + strlen(b.txt) + 1];
  strcpy(newtxt, txt);
  strcat(newtxt, b.txt);
  delete [] txt;
  txt = newtxt;
  return *this;
}

char *String::get_char_ptr()
{
    return txt;
}