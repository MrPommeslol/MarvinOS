
#include "string.h"
#include "user_ad.h"
#include "kprintf.h"

using namespace std;

user_administration::user_administration (String path="C:/Users/Manuela/Leons_Zeug/BS/userfile_template.txt", int current_user = -1): path_to_userfile(path) { // TODO: Standart Path zum Userfile setzten 
}

int user_administration::create_user(String user_name, String password, int user_authorisation = 3){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: It semms that the user: %s already exists\n", user_name.get_char_ptr());
        user_name.destruct_string();
        password.destruct_string();
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO: einbindung des tatsächlichen FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }
    
    String line;
    stringstream new_user_file; //TODO Anpassen des Typs
    int highest_uid;
    int position;

    getline(user_file_read, line); //TODO Anpassen des FileIO
    position = find(line.get_char_ptr(), ':') + 2;
    highest_uid = stoi(substr(line.get_char_ptr(), position)) + 1;
    new_user_file << "highest_uid: " << highest_uid << endl; //TODO Anpassen des FileIO

    while (getline(user_file_read, line)){ //TODO Anpassen des FfileIO in gesamter Schleife
        if(line == "}"){

            new_user_file << "    {" << endl;
            new_user_file << "        u_name: " << user_name << endl;
            new_user_file << "        u_password: " << password << endl;
            new_user_file << "        u_auth: " << user_authorisation << endl;
            new_user_file << "        u_id: " << highest_uid << endl;
            new_user_file << "    }" << endl;
        }
        new_user_file << line << endl;
    }

    user_file_read.close(); //TODO Anpassen des FileIO
    ofstream user_file_write(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_write){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_writing;
    }
    
    user_file_write << new_user_file.str(); //TODO Anpassen des FileIO
    user_file_write.close(); //TODO Anpassen des FileIO
    line.destruct_string();
    user_name.destruct_string();
    password.destruct_string();

    return operation_done; 
}

int user_administration::delete_user(String user_name){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        user_name.destruct_string();
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }
    
    String line;
    String line_buffer;
    String wanted_line = "        u_name: ";
    wanted_line += user_name;
    stringstream new_user_file; this->path_to_userfile

    getline(user_file_read, line); //TODO Anpassen des FileIO
    line_buffer =  line; 

    while(getline(user_file_read, line)){//TODO Anpassen des FileIO
        
        if(line != wanted_line){
            new_user_file << line_buffer << endl;//TODO Anpassen des FileIO
            line_buffer = line;
        }else{
            for(int i = 0; i <= 4; i++){
                getline(user_file_read, line); //TODO Anpassen des FileIO
                line_buffer = line;
            }
        }
    }
    new_user_file << line_buffer << endl; //TODO Anpassen des FileIO

    user_file_read.close(); //TODO Anpassen des FileIO

    ofstream user_file_write(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_write){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfile);
        line.destruct_string();
        line_buffer.destruct_string();
        wanted_line.destruct_string();
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_writing;
    }

    user_file_write << new_user_file.str(); //TODO Anpassen des FileIO
    user_file_write.close(); //TODO Anpassen des FileIO

    line.destruct_string();
    line_buffer.destruct_string();
    wanted_line.destruct_string();
    user_name.destruct_string();

    return operation_done;
}

int user_administration::get_current_user(){
    return this->current_user;
}

user_status user_administration::get_user_status(String user_name){
    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        return user_status::user_file_could_not_be_opened_for_reading;
    }
    
    String wanted_line = "        u_name: ";
    wanted_line = wanted_line + user_name + '\n';
    String line;

    while(getline(user_file_read, line)){ //TODO Anpassen des FileIO
        line = line + '\n';
        if(line == wanted_line){
            user_file_read.close(); //TODO FileIO Anpassen
            user_name.destruct_string();
            return user_status::user_exists;
        }
    }
    user_file_read.close(); //TODO Anpassen des FileIO
    line.destruct_string();
    wanted_line.destruct_string();
    user_name.destruct_string();

    return user_status::user_does_not_exist;
}

int user_administration::get_user_id(String user_name){
    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }
    String line;
    String wanted_line = "        u_name: ";
    int uid;
    int position;
    wanted_line = wanted_line + user_name + '\n';

    while (getline(user_file_read, line)){
        line = line + '\n';
        if(line == wanted_line){
            for(int i = 0; i < 3; i++) getline(user_file_read, line);
            position = find(line.get_char_ptr(), ':') +2;
            uid = stoi(substr(line.get_char_ptr(), position));
            
            user_file_read.close();
            line.destruct_string();
            wanted_line.destruct_string();
            user_name.destruct_string();

            return uid;
        }
    }
    kprintf("Error: Unknown Error\n");

    line.destruct_string();
    wanted_line.destruct_string();
    user_name.destruct_string();

    return operation_could_not_be_done;
    
    
}

int user_administration::login(String user_name, String password){
    int proof_login = validate_user(user_name, password);
    if(proof_login == user_file_could_not_be_opened_for_reading){   
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if (proof_login == operation_could_not_be_done){ 
        user_name.destruct_string();
        password.destruct_string();
        return operation_could_not_be_done;
    }
    this->current_user = get_user_id(user_name);

    user_name.destruct_string();
    password.destruct_string();

    return operation_done;
}

int user_administration::print_user(String user_name){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
            
        user_name.destruct_string();
        return status;
    } else if(status == user_does_not_exist){ 
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        user_name.destruct_string();
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }

    String line;
    String wanted_line = "        u_name: ";
    wanted_line += user_name;
    String output;

    while(getline(user_file_read, line)){//TODO Anpassen des FileIO in gesamter Schleife
        if(line == wanted_line){
            output = "Username: " + *substr(line.get_char_ptr(), (find(line.get_char_ptr(), ':')+2));
            getline(user_file_read, line); 
            getline(user_file_read, line);
            output += " User Authorisation: " + *substr(line.get_char_ptr(), (find(line.get_char_ptr(), ':') +2));
            getline(user_file_read, line);
            output += " User ID: " + *substr(line.get_char_ptr(), (find(line.get_char_ptr(), ':')+2));
            break;
        }
    }
    tprintf("%s\n", output.get_char_ptr());
    user_file_read.close(); //TODO Anpassen des FileIO
    line.destruct_string();
    wanted_line.destruct_string();
    output.destruct_string();
    user_name.destruct_string();
    return operation_done;
}

int user_administration::set_auth(String user_name, int user_authorisation){
    user_status status = this->get_user_status(user_name);
    if(status==user_status::user_file_could_not_be_opened_for_reading){
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        user_name.destruct_string();
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO FileIO Anpassen
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        user_name.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }

    stringstream new_user_file; //TODO FileIO Anpassen
    String line;
    String wanted_line = "        u_name: ";
    wanted_line += user_name;

    while(getline(user_file_read, line)){ //TODO FileIO in Schleife anpassen
        if (line == wanted_line){
            for(int i = 0; i < 2; ++i){
                new_user_file << line << endl;
                getline(user_file_read, line);
            }
            new_user_file << "        u_auth: " << user_authorisation << endl;
        } else {
            new_user_file << line << endl;
        }
    }
    
    user_file_read.close();//TODO FileIO Anpassen

    ofstream user_file_write(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_write){
        kprintf("Cannot open: %s for writing!", this->path_to_userfile);
        return user_file_could_not_be_opened_for_writing;
    }

    user_file_write << new_user_file.str(); //TODO FileIO Anpassen
    user_file_write.close();//TODO FileIO Anpassen
    line.destruct_string();
    wanted_line.destruct_string();
    user_name.destruct_string();
    return operation_done;
}

int user_administration::set_password (String user_name, String password){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        user_name.destruct_string();
        password.destruct_string();
        return operation_could_not_be_done;
    }
    
    ifstream user_file_read(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_read){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfile);
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_writing;
    }
    
    String wanted_line = "        u_name: ";
    wanted_line += user_name;
    String line;
    stringstream temp_userfile;//TODO FileIO Anpassen
    
    do
    {
        getline(user_file_read, line);//TODO FileIO Anpassen
        temp_userfile << line << endl;//TODO FileIO Anpassen
    } while (line != "all_user:");

    while(getline(user_file_read, line)){//TODO FileIO Anpassen
        
        temp_userfile << line << endl;//TODO FileIO Anpassen

        if(line == wanted_line){
            getline(user_file_read, line);//TODO FileIO Anpassen
            temp_userfile << "        u_password: " << password << endl;//TODO FileIO Anpassen
        }
    }

    user_file_read.close();//TODO FileIO Anpassen

    ofstream user_file_write(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_write){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_writing;
    }

    user_file_write << temp_userfile.str();//TODO FileIO Anpassen
    user_file_write.close();//TODO FileIO Anpassen
    line.destruct_string();
    wanted_line.destruct_string();
    user_name.destruct_string();
    password.destruct_string();
    return operation_done;
}

int user_administration::validate_user(String user_name, String password){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        user_name.destruct_string();
        password.destruct_string();
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: Wrong Username or Password!\n");
        user_name.destruct_string();
        password.destruct_string();
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO FileIO Anpassen
    String line;
    String wanted_line = "        u_name: ";
    wanted_line += user_name;
    String is_password;
    while(getline(user_file_read, line)){//TODO FileIO Anpassen
        if(line == wanted_line){
            getline(user_file_read, line);//TODO FileIO Anpassen
            is_password = substr(line.get_char_ptr(), (find(line.get_char_ptr(), ':') +2));
            if(!(is_password == password)){
                tprintf("Error: Wrong Username or Password!\n");
                user_file_read.close();//TODO FileIO Anpassen
                line.destruct_string();
                wanted_line.destruct_string();
                is_password.destruct_string();
                user_name.destruct_string();
                password.destruct_string();
                return operation_could_not_be_done;
            } else {
                user_file_read.close();//TODO FileIO Anpassen
                line.destruct_string();
                wanted_line.destruct_string();
                is_password.destruct_string();
                user_name.destruct_string();
                password.destruct_string();
                return operation_could_not_be_done;
            }
        }
    }
    user_file_read.close();//TODO FileIO Anpassen
    kprintf("Error: Unknow Error\n");
    line.destruct_string();
    wanted_line.destruct_string();
    is_password.destruct_string();
    user_name.destruct_string();
    password.destruct_string();
    return operation_could_not_be_done;
}

int user_administration::validate_user_auth(int needed_authorisation){
    int uid = this->current_user;

    ifstream user_file_read(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_reading;
    }
    
    String line;
    String line_buffer;
    String wanted_line = "        u_id: " + uid;
    int is_authorisation;
    int postion;
    
    while(getline(user_file_read, line)){//TODO FileIO Anpassen
        if(line  == wanted_line){
            postion = find(line_buffer.get_char_ptr(), ':') +2;
            is_authorisation = stoi(substr(line_buffer.get_char_ptr(), postion));
            if(is_authorisation > needed_authorisation){
                tprintf("Error: Not Authorized!\n");
                user_file_read.close();//TODO FileIO Anpassen
                line.destruct_string();
                line_buffer.destruct_string();
                wanted_line.destruct_string();
                return operation_could_not_be_done;
            } else{
                user_file_read.close();//TODO FileIO Anpassen
                line.destruct_string();
                line_buffer.destruct_string();
                wanted_line.destruct_string();
                return operation_done;
            }
        }
        line_buffer = line;
    }
    user_file_read.close();//TODO FileIO Anpassen
    kprintf("Error: Unknown Error!\n");
    line.destruct_string();
    line_buffer.destruct_string();
    wanted_line.destruct_string();
    return operation_could_not_be_done;  
}