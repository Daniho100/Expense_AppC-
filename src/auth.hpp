#pragma once
#include <string>

namespace auth {

// Hash password using bcrypt
std::string hash_password_bcrypt(const std::string& password);

// Verify bcrypt hashed password
bool verify_password_bcrypt(const std::string& stored_hash, const std::string& password);

// Fallback using Argon2/libsodium
std::string hash_password_argon2(const std::string& password);
bool verify_password_argon2(const std::string& stored_hash, const std::string& password);

}
