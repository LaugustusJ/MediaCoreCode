
#include "CRSACrypto.h"
#include <fstream>
#include <sstream>
#include <vector>
#include <memory>
#include"logger.h"
std::string sServerRunPrivateKey =
"-----BEGIN PRIVATE KEY-----\n"
"MIIEvAIBADANBgkqhkiG9w0BAQEFAASCBKYwggSiAgEAAoIBAQC7rpy7XF4wY+2A\n"
"sOB322h+u7JZrplnNKF7mQ+VrQQlnrbngS8SxeDGN7s0uLlyk6HWr0bYnVom+HfA\n"
"XQuhYkPmzuAVCBekkLglGkqNkZeDt80JQi/8YGt41Jb1KvTSj4RuLlnbzf14dedR\n"
"210fvqmoVMmYbd1FysDYEDmr7JZ9t1i3aCqnq9/hw2IHleCN69V/Fg3KVRbCyUK7\n"
"G4OurBLkJu3ITYgPqpRUMaFr3wYHM3T/x1P8WuIOOFSq3QG5ip17Vxv6tAtwJspT\n"
"CUfvhfFTAuzVHGdFoFh9QdrDclmblFbXrPLT3PAYxRuqJKJvK5yD8nOkP+CCcOzL\n"
"QPZGmRurAgMBAAECggEAM+2zNe/vq6nqa+IEqYUOm4opZcD2duTMDVujQUGW1SXd\n"
"654FvUb80ztWU9cMkJQigjkK/CJFcGTtFU9pSWTb7r+spoUPrZvRJ4rnt9XhuzMe\n"
"ywICLu0qr0r63ajeBmhpNuciO7v59tuAfliYopDpdkbHZKJ5R7c6tk1+93/Ff9DB\n"
"8zA9ok0q96vYnNBteijIrClYADgaMY9MXGfPNrPEwasbtQjkAsbYqr7sbPtnipKu\n"
"c2oU/D8NFIBhLQ/VvNfoWrKiA7DEO5RW/GNg8QT4DptHrWm2qw12fYrVDR5upqD5\n"
"Zz9mcmi80+20+arO18hsM0k9muFGUq2uro3LmTS7qQKBgQD04vVh7U0aKj1KxAqW\n"
"HPfu8S9XaSQYpHr/oIc/MdEgsddPCFV+WBf9IsJL5FK2vKKsvf0zVHz0yK6aRnCN\n"
"AGqSbRxBlzgfcoE/6dC6psY7d1v3ZjrAU8zfDwXMiHePpvMEd8b7ko6Y5kaVa/ac\n"
"HG+zxgaCoiR4/qDyM2ypPDmFlwKBgQDEMxBbR0FueHKXDMB/P354YQGMW1hY+M02\n"
"Ijbs4P5q+7DUqgVvab4cHnO8iPn0xH+vZN1zB3HSSNXJKuEAiY2GVrYe3rjtKF+b\n"
"UGHibHROOXX+apzBbuFxgqidKSfw8sk38VgAH7PqZS8ga1T4A24TzjxYLiDdeH1i\n"
"UGLOEGWlDQKBgGCdKjJ4bPLlt0jID2UqCKc8gHD8CkGuotg3fSRxgxBjGY8UuqYe\n"
"G1jDXeSTMA7oXUXJrxuRObtZcYlsQPtgLquWYI+AGaROiK+uj6sUISFU9fOlYYh/\n"
"h1R5mNAZBxKlyzr4Bok6SQgJ0c8hySnODkPe3LKtRbZ2vwjPQQ+Dsy4BAoGAFQo0\n"
"0tUNWz9nanNfoUW51kbw15BkJQZpW0jIAxcNsYNULzocYxo/3NwXJTy7MVhxKOn0\n"
"JYXC2v4cjvoeLuSRXLqnxR+1TRlrR0iTdqiSwGDBGotsTAIMAxQz6MalFd2zXmBv\n"
"Q3Qi4xv+tcdM0VvszgrrxbkMpTNqnsRoFBkGDXECgYAxKQvdbKvA0JaaukFfCxMV\n"
"dJpPUQem/OltJOfW80W9OnJCXSxQXCOV94alKcmn190Lmjwf5nRd+MVbxf6A/D1q\n"
"9MSugZu6IJxDP6gW6VwkaEr8zSU6AjMhkHRYvEz1jy0yTOgQK6AoPhPU3U87ONtP\n"
"kgGq5IEwUxNFMJ/kPMvBGQ==\n"
"-----END PRIVATE KEY-----";



static const std::string base64_chars =
"ABCDEFGHIJKLMNOPQRSTUVWXYZ"
"abcdefghijklmnopqrstuvwxyz"
"0123456789+/";

CRSACrypto::CRSACrypto() 
{
#if defined(ENABLE_OPENSSL)
    m_publicKey=nullptr ;
    m_privateKey=nullptr ;
    OpenSSL_add_all_algorithms();
    ERR_load_crypto_strings();
#else
  //  InfoL << ENABLE_OPENSSL   if false ;

#endif
}

CRSACrypto::~CRSACrypto()
{
#if defined(ENABLE_OPENSSL)
    if (m_publicKey)
    {
        RSA_free(m_publicKey);
    }
    if (m_privateKey)
    {
        RSA_free(m_privateKey);
    }
    EVP_cleanup();
    ERR_free_strings();
#endif
}

bool CRSACrypto::loadPublicKey(const std::string& publicKeyPath)
{
    clearError();

    std::ifstream file(publicKeyPath);
    if (!file.is_open()) {
        m_lastError = "无法打开公钥文件: " + publicKeyPath;
        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
    std::string publicKeyStr = buffer.str();
    file.close();
#if defined(ENABLE_OPENSSL)
    BIO* bio = BIO_new_mem_buf(publicKeyStr.c_str(), -1);
    if (!bio) {
        m_lastError = "创建BIO失败";
        return false;
    }

    m_publicKey = PEM_read_bio_RSA_PUBKEY(bio, nullptr, nullptr, nullptr);
    BIO_free(bio);

    if (!m_publicKey) {
        m_lastError = "读取公钥失败";
        handleOpenSSLError();
        return false;
    }
#else 
    return false;
#endif
    return true;
}
bool CRSACrypto::loadPrivateKeyStr(  std::string  privateKeyPath)
{
    m_sServerRunPrivateKey = privateKeyPath ;
#if defined(ENABLE_OPENSSL)
    BIO* bio = BIO_new_mem_buf(m_sServerRunPrivateKey.c_str(), -1);
    if (!bio) {
        m_lastError = "创建BIO失败";
        InfoL << m_lastError;
        return false;
    }

    m_privateKey = PEM_read_bio_RSAPrivateKey(bio, nullptr, nullptr,
        const_cast<char*>(m_sServerRunPrivateKey.c_str()));
    BIO_free(bio);

    if (!m_privateKey)
    {
        m_lastError = "读取私钥失败";
        InfoL << m_lastError;

        handleOpenSSLError();
        return false;
    }
#else
    InfoL << "open ssl is not enabled loadPrivateKeyStr err";
    return false;
#endif
    return true;
}
bool CRSACrypto::loadPrivateKey(const std::string& privateKeyPath, const char* passphrase)
{
    clearError();

    std::ifstream file(privateKeyPath);
    if (!file.is_open()) {
        m_lastError = "无法打开私钥文件: " + privateKeyPath;
        InfoL << m_lastError;

        return false;
    }

    std::stringstream buffer;
    buffer << file.rdbuf();
  
    file.close(); 
    std::string privateKeyStr = buffer.str();
 
    return loadPrivateKeyStr(privateKeyStr);
}

std::string CRSACrypto::encrypt(const std::string& plaintext)
{
    clearError();
#if defined(ENABLE_OPENSSL)
    if (!m_publicKey) {
        m_lastError = "公钥未加载";
        InfoL << m_lastError;

        return "";
    }

    int rsaSize = RSA_size(m_publicKey);
    std::vector<unsigned char> encrypted(rsaSize);

    int result = RSA_public_encrypt(plaintext.length(),
        reinterpret_cast<const unsigned char*>(plaintext.c_str()),
        encrypted.data(), m_publicKey, RSA_PKCS1_PADDING);

    if (result == -1) {
        m_lastError = "加密失败";
        handleOpenSSLError();
        return "";
    }

    return base64Encode(encrypted.data(), result);
#else
    return "";
#endif
}

std::string CRSACrypto::decrypt(const std::string& ciphertext)
{
    clearError();
#if defined(ENABLE_OPENSSL)
    if (!m_privateKey) {
        m_lastError = "私钥未加载";
        return "";
    }

    std::string decoded = base64Decode(ciphertext);
    if (decoded.empty()) {
        m_lastError = "Base64解码失败";
        return "";
    }

    int rsaSize = RSA_size(m_privateKey);
    std::vector<unsigned char> decrypted(rsaSize);

    int result = RSA_private_decrypt(decoded.length(),
        reinterpret_cast<const unsigned char*>(decoded.c_str()),
        decrypted.data(), m_privateKey, RSA_PKCS1_PADDING);

    if (result == -1) {
        m_lastError = "解密失败";
        handleOpenSSLError();
        return "";
    }

    return std::string(reinterpret_cast<char*>(decrypted.data()), result);
#else
return "";
#endif
}

std::string CRSACrypto::getLastError() const
{
    return m_lastError;
}

void CRSACrypto::clearError()
{
    m_lastError.clear();
}

void CRSACrypto::handleOpenSSLError()
{
#if defined(ENABLE_OPENSSL)
    char buffer[256];
    ERR_error_string_n(ERR_get_error(), buffer, sizeof(buffer));
    if (!m_lastError.empty()) {
        m_lastError += "; ";
    }
    m_lastError += buffer;
#endif
}

std::string CRSACrypto::base64Encode(const unsigned char* data, size_t length) {
    std::string ret;
    int i = 0;
    int j = 0;
    unsigned char char_array_3[3];
    unsigned char char_array_4[4];

    size_t pos = 0;
    while (length--) {
        char_array_3[i++] = *(data++);
        if (i == 3) {
            char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
            char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
            char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
            char_array_4[3] = (char_array_3[2] & 0x3f);

            for (i = 0; (i < 4); i++)
                ret += base64_chars[char_array_4[i]];
            i = 0;
        }
    }

    if (i) {
        for (j = i; j < 3; j++)
            char_array_3[j] = '\0';

        char_array_4[0] = (char_array_3[0] & 0xfc) >> 2;
        char_array_4[1] = ((char_array_3[0] & 0x03) << 4) + ((char_array_3[1] & 0xf0) >> 4);
        char_array_4[2] = ((char_array_3[1] & 0x0f) << 2) + ((char_array_3[2] & 0xc0) >> 6);
        char_array_4[3] =( char_array_3[2] & 0x3f);

        for (j = 0; (j < i + 1); j++)
            ret += base64_chars[char_array_4[j]];

        while ((i++ < 3))
            ret += '=';
    }

    return ret;
}

std::string CRSACrypto::base64Decode(const std::string& encoded) {
    size_t in_len = encoded.size();
    int i = 0;
    int j = 0;
    int in_ = 0;
    unsigned char char_array_4[4], char_array_3[3];
    std::string ret;

    while (in_len-- && (encoded[in_] != '='))
    {
        char_array_4[i++] = encoded[in_]; in_++;
        if (i == 4) {
            for (i = 0; i < 4; i++)
                char_array_4[i] = base64_chars.find(char_array_4[i]);

            char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
            char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
            char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

            for (i = 0; (i < 3); i++)
                ret += char_array_3[i];
            i = 0;
        }
    }

    if (i)
    {
        for (j = i; j < 4; j++)
            char_array_4[j] = 0;

        for (j = 0; j < 4; j++)
            char_array_4[j] = base64_chars.find(char_array_4[j]);

        char_array_3[0] = (char_array_4[0] << 2) + ((char_array_4[1] & 0x30) >> 4);
        char_array_3[1] = ((char_array_4[1] & 0xf) << 4) + ((char_array_4[2] & 0x3c) >> 2);
        char_array_3[2] = ((char_array_4[2] & 0x3) << 6) + char_array_4[3];

        for (j = 0; (j < i - 1); j++)
            ret += char_array_3[j];
    }

    return ret;
}
