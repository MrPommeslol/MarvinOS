#pragma once

#ifndef _USER_ADMINISTRATION

#define _USER_ADMINISTRATION


using namespace std;

typedef enum {
    user_exists = 1,
    user_does_not_exist = 0,
    user_file_could_not_be_opened_for_reading = 2
} user_status;

typedef enum{
    operation_done = 0,
    operation_could_not_be_done = 1,
    user_file_could_not_be_opened_for_reading = 2,
    user_file_could_not_be_opened_for_writing = 3,
} operation_status;
class user_administration
{
private:
    String path_to_userfile;
    int current_user;
public:

    user_administration(String path, int current_user);
    
    int create_user(String user_name, String password, int user_authorisation);
    
    int delete_user(String user_name);

    String hash_password(String password);

    int get_current_user();
    
    user_status get_user_status(String user_name);

    int login(String user_name, String password);

    int print_user(String user_name);

    int set_auth(String user_name, int user_authorisation);

    int set_password(String user_name, String password);   

    int validate_user(String user_name, String password);

    int validate_user_auth(int needed_authorisation);
};

#endif