#pragma once
#include <stddef.h>

size_t strlen(const char *s);

int find(char *text, char searched_char);

int stoi(char *text);

char* substr(char *text, int start_position);

void strcpy(char *dest, const char *src);

int strcmp(const char *a, const char *b);

void strcat(char *dest, const char *src);

class String
{
  
  public:
    String(unsigned int size = 0);
    
    String(const String &orig);

    String(const char *str);
    
    ~String();
    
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