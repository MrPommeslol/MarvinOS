
#include "String.h"
#include "user_ad.h"
#include "kprintf.h"

using namespace std;

user_administration::user_administration (String path="C:/Users/Manuela/Leons_Zeug/BS/userfile_template.txt", int current_user = -1): path_to_userfile(path) { // TODO: Standart Path zum Userfile setzten 
}

int user_administration::create_user(String user_name, String password, int user_authorisation = 3){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: It semms that the user: %s already exists\n", user_name.get_char_ptr());
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO: einbindung des tatsächlichen FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_reading;
    }
    
    String hashed_password = this->hash_password(password);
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
            new_user_file << "        u_password: " << hashed_password << endl;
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

    return operation_done; 
}

int user_administration::delete_user(String user_name){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_reading;
    }
    
    String line;
    String line_buffer;
    String wanted_line = "        u_name: " + user_name;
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
        return user_file_could_not_be_opened_for_writing;
    }

    user_file_write << new_user_file.str(); //TODO Anpassen des FileIO
    user_file_write.close(); //TODO Anpassen des FileIO

    return operation_done;
}

int user_administration::get_current_user(){
    return this->current_user;
}

user_status user_administration::get_user_status(String user_name){
    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        return user_status::user_file_could_not_be_opened_for_reading;
    }
    
    String wanted_line = "        u_name: ";
    wanted_line = wanted_line + user_name + '\n';
    String line;

    while(getline(user_file_read, line)){ //TODO Anpassen des FileIO
        line = line + '\n';
        if(line == wanted_line){
            user_file_read.close(); //TODO FileIO Anpassen
            return user_status::user_exists;
        }
    }
    user_file_read.close(); //TODO Anpassen des FileIO
    return user_status::user_does_not_exist;
}

String user_administration::hash_password(String password){ //TODO Hashverfahren entwickeln und einfügen
    size_t hashed_password;
    hashed_password = hash<String>{}(password);
    return to_string(hashed_password);
}

int user_administration::print_user(String user_name){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        return status;
    } else if(status == user_does_not_exist){ 
        tprintf("Error: user: %s does not exist!\n", user_name.get_char_ptr());
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO Anpassen des FileIO
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfile);
        return user_file_could_not_be_opened_for_reading;
    }

    String line;
    String wanted_line = "        u_name: ";
    wanted_line += user_name;
    String output;

    while(getline(user_file_read, line)){//TODO Anpassen des FileIO in gesamter Schleife
        if(line == wanted_line){
            output = "Username: " + *substr(line, (find(line, ':')+2));
            getline(user_file_read, line); 
            getline(user_file_read, line);
            output += " User Authorisation: " + *substr(line, (find(line, ':') +2));
            getline(user_file_read, line);
            output += " User ID: " + *substr(line, (find(line, ':')+2));
            break;
        }
    }
    tprintf("%s\n", output);
    user_file_read.close(); //TODO Anpassen des FileIO
    return operation_done;
}

int user_administration::set_auth(String user_name, int user_authorisation){
    user_status status = this->get_user_status(user_name);
    if(status==user_status::user_file_could_not_be_opened_for_reading){
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name);
        return operation_could_not_be_done;
    }

    ifstream user_file_read(this->path_to_userfile); //TODO FileIO Anpassen
    if(!user_file_read){
        kprintf("Cannot open: %s for reading!\n", this->path_to_userfil);
        return user_file_could_not_be_opened_for_reading;
    }

    stringstream new_user_file; //TODO FileIO Anpassen
    String line;
    String wanted_line = "        u_name: " + user_name;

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
    return operation_done;
}

int user_administration::set_password (String user_name, String password){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: user: %s does not exist!\n", user_name);
        return operation_could_not_be_done;
    }
    
    ifstream user_file_read(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_read){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfil);
        return user_file_could_not_be_opened_for_writing;
    }
    
    String hashed_password = this->hash_password(password);
    String wanted_line = "        u_name: " + user_name;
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
            temp_userfile << "        u_password: " << hashed_password << endl;//TODO FileIO Anpassen
        }
    }

    user_file_read.close();//TODO FileIO Anpassen

    ofstream user_file_write(this->path_to_userfile);//TODO FileIO Anpassen
    if(!user_file_write){
        kprintf("Cannot open: %s for writing!\n", this->path_to_userfil);
        return user_file_could_not_be_opened_for_writing;
    }

    user_file_write << temp_userfile.str();//TODO FileIO Anpassen
    user_file_write.close();//TODO FileIO Anpassen
    return operation_done;
}

int user_administration::validate_user(String user_name, String password){
    user_status status = this->get_user_status(user_name);
    if(status == user_status::user_file_could_not_be_opened_for_reading){
        return user_file_could_not_be_opened_for_reading;
    }else if(status == user_does_not_exist){
        tprintf("Error: Wrong Username or Password!\n");
        return operation_could_not_be_done;
    }

    String hashed_password = this->hash_password(password);
    ifstream user_file_read(this->path_to_userfile); //TODO FileIO Anpassen
    String line;
    String wanted_line = "        u_name: " + user_name;
    String is_password;
    while(getline(user_file_read, line)){//TODO FileIO Anpassen
        if(line == wanted_line){
            getline(user_file_read, line);//TODO FileIO Anpassen
            is_password = substr(line, (find(line, ":") +2));
            if(!(is_password == hashed_password)){
                tprintf("Error: Wrong Username or Password!\n");
                user_file_read.close();//TODO FileIO Anpassen
                return operation_could_not_be_done;
            } else {
                user_file_read.close();//TODO FileIO Anpassen
                return operation_could_not_be_done;
            }
        }
    }
    user_file_read.close();//TODO FileIO Anpassen
    kprintf("Error: Unknow Error\n");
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
            postion = find(line_buffer, ":") +2;
            is_authorisation = stoi(substr(line_buffer, postion));
            if(is_authorisation > needed_authorisation){
                tprintf("Error: Not Authorized!\n");
                user_file_read.close();//TODO FileIO Anpassen
                return operation_could_not_be_done;
            } else{
                user_file_read.close();//TODO FileIO Anpassen
                return operation_done;
            }
        }
        line_buffer = line;
    }
    user_file_read.close();//TODO FileIO Anpassen
    kprintf("Error: Unknown Error!\n");
    return operation_could_not_be_done;  
}
int main(){
    user_administration uad;
    uad.create_user("Leon", "leonistsuper");
    uad.create_user("Emil", "emilistsuper", 2);
    uad.create_user("Lenny", "lennyistsuper", 1);
    uad.print_user("Emil");
    uad.validate_user("Lenny", "lennyistsuper");
    uad.validate_user("Lunny", "lennyistsuper");
    uad.validate_user("Lenny", "lennyistsuper1");
    uad.delete_user("Lenny");
    uad.validate_user_auth("Emil", 3);
    uad.validate_user_auth("Leon", 3);
    uad.validate_user_auth("Lenny", 1);
    uad.validate_user_auth("Lenny", 0);
    uad.set_auth("Lenny", 3);
    uad.validate_user_auth("Lenny", 2);
    uad.set_password("Leon", "LeonIstNichtSuper");
    return 0;
}