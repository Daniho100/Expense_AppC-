#include "Auth.hpp"
#include <sodium.h>
#include <iostream>
#include <cstring>

namespace auth {

std::string hash_password_argon2(const std::string& password) {
    if (sodium_init() < 0) {
        return "";
    }
    char hashed[crypto_pwhash_STRBYTES];
    if (crypto_pwhash_str(
            hashed,
            password.c_str(),
            password.size(),
            crypto_pwhash_OPSLIMIT_INTERACTIVE,
            crypto_pwhash_MEMLIMIT_INTERACTIVE) != 0) {
        return "";
    }
    return std::string(hashed);
}

bool verify_password_argon2(const std::string& stored_hash, const std::string& password) {
    if (crypto_pwhash_str_verify(stored_hash.c_str(), password.c_str(), password.size()) == 0)
        return true;
    return false;
}


std::string hash_password_bcrypt(const std::string& password) {
    
    return hash_password_argon2(password);
}

bool verify_password_bcrypt(const std::string& stored_hash, const std::string& password) {
    return verify_password_argon2(stored_hash, password);
}

} 
