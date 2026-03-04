
#ifndef RSA_CRYPTO_H
#define RSA_CRYPTO_H

#include <string>
#if defined(ENABLE_OPENSSL)
#include <openssl/rsa.h>
#include <openssl/pem.h>
#include <openssl/err.h>

#ifdef _WIN32
#pragma comment(lib ,"libcrypto.lib")
#pragma comment(lib ,"libssl.lib")
#pragma comment(lib, "Crypt32.lib")
#pragma comment(lib, "ws2_32.lib")
#endif

#endif
class CRSACrypto {
public:
    CRSACrypto();
    ~CRSACrypto();

    /**
     * 加载公钥文件
     * @param publicKeyPath 公钥文件路径
     * @return 成功返回true，失败返回false
     */
    bool loadPublicKey(const std::string& publicKeyPath);

    /**
     * 加载私钥文件
     * @param privateKeyPath 私钥文件路径
     * @param passphrase 私钥密码（可选）
     * @return 成功返回true，失败返回false
     */
    bool loadPrivateKey(const std::string& privateKeyPath, const char* passphrase = nullptr);
    /**
 * 加载私钥文件
 * @param privateKeyPath 私钥文件路径
 * @param passphrase 私钥密码（可选）
 * @return 成功返回true，失败返回false
 */
    bool loadPrivateKeyStr(std::string  privateKeyPath);
    /**
     * 使用公钥加密数据
     * @param plaintext 明文数据
     * @return 加密后的Base64编码字符串
     */
    std::string encrypt(const std::string& plaintext);

    /**
     * 使用私钥解密数据
     * @param ciphertext Base64编码的密文数据
     * @return 解密后的原始数据
     */
    std::string decrypt(const std::string& ciphertext);

    /**
     * 获取错误信息
     * @return 错误描述
     */
    std::string getLastError() const;

private:
#if defined(ENABLE_OPENSSL)
    RSA* m_publicKey;
    RSA* m_privateKey;
#endif
    std::string m_lastError;
    std::string m_sServerRunPrivateKey;
    void clearError();
    std::string base64Encode(const unsigned char* data, size_t length);
    std::string base64Decode(const std::string& encoded);
    void handleOpenSSLError();
};
extern std::string sServerRunPrivateKey;
#endif
