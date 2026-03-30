#define NOMINMAX
#include <Windows.h>
#include <bcrypt.h>
#include <wincrypt.h>

#include <array>
#include <algorithm>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#include "MD5.h"

#pragma comment(lib, "bcrypt.lib")
#pragma comment(lib, "Crypt32.lib")

using UCHAR = unsigned char;
constexpr std::size_t READ_SIZE = 0x1000;
constexpr std::size_t KG_DB_PAGE_SIZE = 1024;

typedef struct KGFileHead {
    DWORD dwMagic[4];
    DWORD dwOffset;
    DWORD dwFileType;
    DWORD dwKeyType;
    UCHAR KeyTest[16];
    UCHAR FileKey[16];
} KGFileHead;

static const DWORD MAGIC_M1[4] = { 0xEB32D57C, 0x4B7F0286, 0x8EA6AFA8, 0x1499FF0F };
static const UCHAR KEY_MAGIC_M1_KEY[16] = {
    0x14, 0xE3, 0x10, 0xB1, 0x0D, 0x3B, 0x6F, 0x41,
    0x85, 0x6B, 0x79, 0x27, 0x8B, 0xFD, 0x61, 0x85
};
static const WORD OFFSET_TABLE[16] = { 14, 15, 12, 13, 10, 11, 8, 9, 6, 7, 4, 5, 2, 3, 0, 1 };
static const UCHAR MAGIC_KEY_TEST[16] = {
    0x38, 0x85, 0xED, 0x92, 0x79, 0x5F, 0xF8, 0x4C,
    0xB3, 0x03, 0x61, 0x41, 0x16, 0xA0, 0x1D, 0x47
};

static const UCHAR FLAC_MAGIC[4] = { 0x66, 0x4C, 0x61, 0x43 };
static const UCHAR MP3_ID3_MAGIC[3] = { 0x49, 0x44, 0x33 };
static const UCHAR MP3_FRAME_MAGIC[2] = { 0xFF, 0xFB };
static const UCHAR OGG_MAGIC[4] = { 0x4F, 0x67, 0x67, 0x53 };

static const UCHAR KG_DB_MASTER_KEY[16] = {
    0x1d, 0x61, 0x31, 0x45, 0xb2, 0x47, 0xbf, 0x7f,
    0x3d, 0x18, 0x96, 0x72, 0x14, 0x4f, 0xe4, 0xbf
};
static const UCHAR SQLITE_MAGIC[16] = {
    0x53, 0x51, 0x4c, 0x69, 0x74, 0x65, 0x20, 0x66,
    0x6f, 0x72, 0x6d, 0x61, 0x74, 0x20, 0x33, 0x00
};

static const char EKEY_V2_PREFIX[] = "UVFNdXNpYyBFbmNWMixLZXk6";
static const UCHAR EKEY_V2_KEY1[16] = {
    0x33, 0x38, 0x36, 0x5A, 0x4A, 0x59, 0x21, 0x40,
    0x23, 0x2A, 0x24, 0x25, 0x5E, 0x26, 0x29, 0x28
};
static const UCHAR EKEY_V2_KEY2[16] = {
    0x2A, 0x2A, 0x23, 0x21, 0x28, 0x23, 0x24, 0x25,
    0x26, 0x5E, 0x61, 0x31, 0x63, 0x5A, 0x2C, 0x54
};

static inline std::uint32_t ReadUInt32LE(const UCHAR* p) {
    return static_cast<std::uint32_t>(p[0]) |
        (static_cast<std::uint32_t>(p[1]) << 8) |
        (static_cast<std::uint32_t>(p[2]) << 16) |
        (static_cast<std::uint32_t>(p[3]) << 24);
}

static inline void WriteUInt32LE(UCHAR* p, std::uint32_t v) {
    p[0] = static_cast<UCHAR>(v & 0xFF);
    p[1] = static_cast<UCHAR>((v >> 8) & 0xFF);
    p[2] = static_cast<UCHAR>((v >> 16) & 0xFF);
    p[3] = static_cast<UCHAR>((v >> 24) & 0xFF);
}

static inline std::uint64_t ReadUInt64BE(const UCHAR* p) {
    return (static_cast<std::uint64_t>(p[0]) << 56) |
        (static_cast<std::uint64_t>(p[1]) << 48) |
        (static_cast<std::uint64_t>(p[2]) << 40) |
        (static_cast<std::uint64_t>(p[3]) << 32) |
        (static_cast<std::uint64_t>(p[4]) << 24) |
        (static_cast<std::uint64_t>(p[5]) << 16) |
        (static_cast<std::uint64_t>(p[6]) << 8) |
        static_cast<std::uint64_t>(p[7]);
}

static inline void WriteUInt64BE(UCHAR* p, std::uint64_t v) {
    p[0] = static_cast<UCHAR>((v >> 56) & 0xFF);
    p[1] = static_cast<UCHAR>((v >> 48) & 0xFF);
    p[2] = static_cast<UCHAR>((v >> 40) & 0xFF);
    p[3] = static_cast<UCHAR>((v >> 32) & 0xFF);
    p[4] = static_cast<UCHAR>((v >> 24) & 0xFF);
    p[5] = static_cast<UCHAR>((v >> 16) & 0xFF);
    p[6] = static_cast<UCHAR>((v >> 8) & 0xFF);
    p[7] = static_cast<UCHAR>(v & 0xFF);
}

static inline bool IsBase64Char(UCHAR c) {
    return (c >= 'A' && c <= 'Z') ||
        (c >= 'a' && c <= 'z') ||
        (c >= '0' && c <= '9') ||
        c == '+' || c == '/' || c == '=';
}

static inline std::string RemoveExtension(const std::string& path) {
    const std::size_t slashPos = path.find_last_of("/\\");
    const std::size_t dotPos = path.find_last_of('.');
    if (dotPos == std::string::npos || (slashPos != std::string::npos && dotPos < slashPos)) {
        return path;
    }
    return path.substr(0, dotPos);
}

static inline bool FileExists(const std::string& path) {
    const DWORD attr = GetFileAttributesA(path.c_str());
    return (attr != INVALID_FILE_ATTRIBUTES) && ((attr & FILE_ATTRIBUTE_DIRECTORY) == 0);
}

static std::string GetDefaultKggDbPath() {
    char* appData = nullptr;
    std::size_t len = 0;
    if (_dupenv_s(&appData, &len, "APPDATA") != 0 || appData == nullptr) {
        return "";
    }
    std::string dbPath(appData);
    free(appData);
    dbPath += "\\KuGou8\\KGMusicV3.db";
    return dbPath;
}

static bool ReadAllBytes(const std::string& path, std::vector<UCHAR>& out, std::string& err) {
    std::ifstream in(path, std::ios::binary);
    if (!in.is_open()) {
        err = "鏃犳硶鎵撳紑鏂囦欢: " + path;
        return false;
    }
    in.seekg(0, std::ios::end);
    const std::streamoff size = in.tellg();
    if (size < 0) {
        err = "璇诲彇鏂囦欢闀垮害澶辫触: " + path;
        return false;
    }
    in.seekg(0, std::ios::beg);
    out.resize(static_cast<std::size_t>(size));
    if (size > 0) {
        in.read(reinterpret_cast<char*>(out.data()), size);
        if (!in) {
            err = "璇诲彇鏂囦欢鏁版嵁澶辫触: " + path;
            return false;
        }
    }
    return true;
}

static std::array<UCHAR, 16> Md5Digest(const UCHAR* data, std::size_t size) {
    std::array<UCHAR, 16> md5 = { 0 };
    MD5_CTX md5Ctx;
    MD5Init(&md5Ctx);
    MD5Update(&md5Ctx, const_cast<UCHAR*>(data), static_cast<unsigned int>(size));
    MD5Final(md5.data(), &md5Ctx);
    return md5;
}

static std::array<UCHAR, 17> Md5Complex(const UCHAR* fileKey, std::size_t size) {
    const auto md5 = Md5Digest(fileKey, size);
    std::array<UCHAR, 17> output = { 0 };
    for (int i = 0; i < 16; ++i) {
        output[OFFSET_TABLE[i]] = md5[static_cast<std::size_t>(i)];
    }
    output[16] = 0x6B;
    return output;
}

static void LegacyDecrypt(UCHAR* buffer, std::size_t size, std::uint64_t offset, const UCHAR* fileKey, const UCHAR* fixedKey) {
    const std::size_t fileKeySize = 0x11;
    const std::size_t fixedKeySize = 0x10;
    for (std::size_t i = 0; i < size; ++i) {
        const std::uint64_t absOffset = offset + i;
        const UCHAR t1 = fileKey[absOffset % fileKeySize];
        const UCHAR t2 = fixedKey[absOffset % fixedKeySize];
        const UCHAR x = static_cast<UCHAR>(buffer[i] ^ t1);
        const UCHAR v1 = static_cast<UCHAR>(x ^ (x << 4));
        const UCHAR v2 = static_cast<UCHAR>(
            ((absOffset >> 24) & 0xFF) ^
            ((absOffset >> 16) & 0xFF) ^
            ((absOffset >> 8) & 0xFF) ^
            (absOffset & 0xFF) ^
            t2
            );
        buffer[i] = static_cast<UCHAR>(v1 ^ v2);
    }
}

static std::string DetectAudioExt(const UCHAR* data, std::size_t size) {
    if (size >= 4 && std::memcmp(data, FLAC_MAGIC, 4) == 0) return ".flac";
    if ((size >= 3 && std::memcmp(data, MP3_ID3_MAGIC, 3) == 0) ||
        (size >= 2 && std::memcmp(data, MP3_FRAME_MAGIC, 2) == 0)) return ".mp3";
    if (size >= 4 && std::memcmp(data, OGG_MAGIC, 4) == 0) return ".ogg";
    return ".bin";
}

static bool DecryptLegacyFile(const std::string& inputPath, std::string& outputPath, std::string& err) {
    HANDLE hInputFile = INVALID_HANDLE_VALUE;
    HANDLE hOutputFile = INVALID_HANDLE_VALUE;
    KGFileHead kgFileHead{};
    std::array<UCHAR, READ_SIZE> content = { 0 };
    DWORD dwRead = 0;

    hInputFile = CreateFileA(inputPath.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hInputFile == INVALID_HANDLE_VALUE) {
        err = "鏂囦欢鎵撳紑澶辫触: " + inputPath;
        return false;
    }
    if (!ReadFile(hInputFile, &kgFileHead, sizeof(KGFileHead), nullptr, nullptr)) {
        err = "Failed to read file header";
        CloseHandle(hInputFile);
        return false;
    }
    if (std::memcmp(kgFileHead.dwMagic, MAGIC_M1, sizeof(MAGIC_M1)) != 0) {
        err = "鏂囦欢涓嶆槸閰风嫍鍔犲瘑鏂囦欢";
        CloseHandle(hInputFile);
        return false;
    }

    const auto fileKey = Md5Complex(kgFileHead.FileKey, sizeof(kgFileHead.FileKey));
    UCHAR keyTest[16] = { 0 };
    std::memcpy(keyTest, kgFileHead.KeyTest, sizeof(keyTest));
    LegacyDecrypt(keyTest, sizeof(keyTest), 0, fileKey.data(), KEY_MAGIC_M1_KEY);
    if (std::memcmp(keyTest, MAGIC_KEY_TEST, sizeof(MAGIC_KEY_TEST)) != 0) {
        err = "鏂囦欢瀵嗛挜娴嬭瘯鍊间笉鍖归厤";
        CloseHandle(hInputFile);
        return false;
    }

    std::string basePath = RemoveExtension(inputPath);
    hOutputFile = CreateFileA(basePath.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (hOutputFile == INVALID_HANDLE_VALUE) {
        err = "鍒涘缓杈撳嚭鏂囦欢澶辫触";
        CloseHandle(hInputFile);
        return false;
    }

    LARGE_INTEGER liOffset{};
    liOffset.QuadPart = kgFileHead.dwOffset;
    if (!SetFilePointerEx(hInputFile, liOffset, nullptr, FILE_BEGIN)) {
        err = "璁剧疆杈撳叆鍋忕Щ澶辫触";
        CloseHandle(hInputFile);
        CloseHandle(hOutputFile);
        DeleteFileA(basePath.c_str());
        return false;
    }

    LARGE_INTEGER fileSize{};
    if (!GetFileSizeEx(hInputFile, &fileSize)) {
        err = "鑾峰彇鏂囦欢澶у皬澶辫触";
        CloseHandle(hInputFile);
        CloseHandle(hOutputFile);
        DeleteFileA(basePath.c_str());
        return false;
    }
    const std::uint64_t payloadSize = (fileSize.QuadPart > static_cast<LONGLONG>(kgFileHead.dwOffset))
        ? static_cast<std::uint64_t>(fileSize.QuadPart - kgFileHead.dwOffset)
        : 0;

    std::uint64_t filePos = 0;
    std::string ext = ".bin";
    bool extDetected = false;
    while (ReadFile(hInputFile, content.data(), static_cast<DWORD>(content.size()), &dwRead, nullptr) && dwRead > 0) {
        LegacyDecrypt(content.data(), dwRead, filePos, fileKey.data(), KEY_MAGIC_M1_KEY);
        if (!extDetected) {
            ext = DetectAudioExt(content.data(), dwRead);
            extDetected = true;
        }
        DWORD dwWritten = 0;
        if (!WriteFile(hOutputFile, content.data(), dwRead, &dwWritten, nullptr) || dwWritten != dwRead) {
            err = "鍐欏叆杈撳嚭鏂囦欢澶辫触";
            CloseHandle(hInputFile);
            CloseHandle(hOutputFile);
            DeleteFileA(basePath.c_str());
            return false;
        }
        filePos += dwRead;
        if (payloadSize > 0) {
            const double progress = static_cast<double>(filePos) / static_cast<double>(payloadSize) * 100.0;
            std::cout << "\r瑙ｅ瘑杩涘害: " << std::fixed << std::setprecision(2) << std::setw(6) << progress << "%" << std::flush;
        }
    }
    std::cout << std::endl;
    CloseHandle(hInputFile);
    CloseHandle(hOutputFile);

    const std::string finalPath = basePath + ext;
    if (FileExists(finalPath)) {
        DeleteFileA(basePath.c_str());
        err = "杈撳嚭鏂囦欢宸插瓨鍦紝璇峰厛鍒犻櫎: " + finalPath;
        return false;
    }
    if (!MoveFileA(basePath.c_str(), finalPath.c_str())) {
        DeleteFileA(basePath.c_str());
        err = "Failed to rename output file";
        return false;
    }
    outputPath = finalPath;
    return true;
}

// --- KGG section ---
static bool Aes128CbcDecryptNoPadding(const UCHAR* cipher, std::size_t cipherLen, const UCHAR key[16], const UCHAR iv[16], std::vector<UCHAR>& out, std::string& err) {
    if (cipherLen % 16 != 0) {
        err = "AES-CBC input length is not multiple of 16";
        return false;
    }
    BCRYPT_ALG_HANDLE hAlg = nullptr;
    BCRYPT_KEY_HANDLE hKey = nullptr;
    NTSTATUS status = BCryptOpenAlgorithmProvider(&hAlg, BCRYPT_AES_ALGORITHM, nullptr, 0);
    if (status < 0) {
        err = "BCryptOpenAlgorithmProvider 澶辫触";
        return false;
    }
    status = BCryptSetProperty(hAlg, BCRYPT_CHAINING_MODE, reinterpret_cast<PUCHAR>(const_cast<wchar_t*>(BCRYPT_CHAIN_MODE_CBC)), static_cast<ULONG>(sizeof(BCRYPT_CHAIN_MODE_CBC)), 0);
    if (status < 0) {
        err = "BCryptSetProperty 澶辫触";
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return false;
    }
    DWORD keyObjLen = 0;
    DWORD cbResult = 0;
    status = BCryptGetProperty(hAlg, BCRYPT_OBJECT_LENGTH, reinterpret_cast<PUCHAR>(&keyObjLen), sizeof(keyObjLen), &cbResult, 0);
    if (status < 0 || keyObjLen == 0) {
        err = "BCryptGetProperty 澶辫触";
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return false;
    }
    std::vector<UCHAR> keyObj(keyObjLen);
    status = BCryptGenerateSymmetricKey(hAlg, &hKey, keyObj.data(), static_cast<ULONG>(keyObj.size()), const_cast<PUCHAR>(key), 16, 0);
    if (status < 0) {
        err = "BCryptGenerateSymmetricKey 澶辫触";
        BCryptCloseAlgorithmProvider(hAlg, 0);
        return false;
    }
    std::array<UCHAR, 16> ivCopy = { 0 };
    std::memcpy(ivCopy.data(), iv, 16);
    out.resize(cipherLen);
    status = BCryptDecrypt(hKey, const_cast<PUCHAR>(cipher), static_cast<ULONG>(cipherLen), nullptr, ivCopy.data(), 16, out.data(), static_cast<ULONG>(out.size()), &cbResult, 0);
    if (status < 0) {
        err = "BCryptDecrypt 澶辫触";
        out.clear();
    } else {
        out.resize(cbResult);
    }
    if (hKey != nullptr) BCryptDestroyKey(hKey);
    BCryptCloseAlgorithmProvider(hAlg, 0);
    return status >= 0;
}

static bool IsValidKgDbPage1Header(const UCHAR* page) {
    const std::uint32_t o10 = ReadUInt32LE(page + 16);
    const std::uint32_t o14 = ReadUInt32LE(page + 20);
    const std::uint32_t v6 = ((o10 & 0xFF) << 8) | ((o10 & 0xFF00) << 16);
    return (o14 == 0x20204000) && (v6 - 0x200 <= 0xFE00) && ((v6 & (v6 - 1)) == 0);
}

static void DeriveKgDbPageKey(UCHAR aesKey[16], UCHAR aesIv[16], std::uint32_t pageNo) {
    UCHAR keySeed[24] = { 0 };
    std::memcpy(keySeed, KG_DB_MASTER_KEY, 16);
    WriteUInt32LE(keySeed + 16, pageNo);
    WriteUInt32LE(keySeed + 20, 0x546C4173);
    const auto k = Md5Digest(keySeed, sizeof(keySeed));
    std::memcpy(aesKey, k.data(), 16);

    UCHAR ivSeed[16] = { 0 };
    std::uint32_t ebx = pageNo + 1;
    for (int i = 0; i < 16; i += 4) {
        const std::uint32_t quotient = ebx / 0xCE26;
        const std::uint32_t eax = static_cast<std::uint32_t>(0x7FFFFF07u * quotient);
        std::uint32_t ecx = static_cast<std::uint32_t>(0x9EF4u * ebx - eax);
        if ((ecx & 0x80000000u) != 0) ecx = static_cast<std::uint32_t>(ecx + 0x7FFFFF07u);
        ebx = ecx;
        WriteUInt32LE(ivSeed + i, ebx);
    }
    const auto iv = Md5Digest(ivSeed, sizeof(ivSeed));
    std::memcpy(aesIv, iv.data(), 16);
}

static bool DecryptKgMusicDatabase(const std::string& dbPath, std::vector<UCHAR>& db, std::string& err) {
    std::vector<UCHAR> encDb;
    if (!ReadAllBytes(dbPath, encDb, err)) return false;
    if (encDb.empty() || encDb.size() % KG_DB_PAGE_SIZE != 0) {
        err = "KGMusicV3.db 澶у皬寮傚父";
        return false;
    }
    db.resize(encDb.size());
    const std::size_t pageCount = encDb.size() / KG_DB_PAGE_SIZE;
    for (std::size_t i = 0; i < pageCount; ++i) {
        const std::uint32_t pageNo = static_cast<std::uint32_t>(i + 1);
        UCHAR aesKey[16] = { 0 };
        UCHAR aesIv[16] = { 0 };
        DeriveKgDbPageKey(aesKey, aesIv, pageNo);
        const UCHAR* page = encDb.data() + i * KG_DB_PAGE_SIZE;
        UCHAR* outPage = db.data() + i * KG_DB_PAGE_SIZE;
        if (pageNo == 1) {
            if (std::memcmp(page, SQLITE_MAGIC, sizeof(SQLITE_MAGIC)) == 0) {
                std::memcpy(outPage, page, KG_DB_PAGE_SIZE);
                continue;
            }
            if (!IsValidKgDbPage1Header(page)) {
                err = "KGMusicV3.db 澶存牸寮忎笉鏀寔";
                return false;
            }
            UCHAR backup[8] = { 0 };
            std::memcpy(backup, page + 16, 8);
            std::array<UCHAR, KG_DB_PAGE_SIZE> fixedPage = { 0 };
            std::memcpy(fixedPage.data(), page, KG_DB_PAGE_SIZE);
            std::memcpy(fixedPage.data() + 16, fixedPage.data() + 8, 8);
            std::vector<UCHAR> plain;
            if (!Aes128CbcDecryptNoPadding(fixedPage.data() + 16, KG_DB_PAGE_SIZE - 16, aesKey, aesIv, plain, err)) return false;
            if (plain.size() != KG_DB_PAGE_SIZE - 16) {
                err = "KGMusicV3.db page1 decrypted size mismatch";
                return false;
            }
            std::memcpy(outPage, SQLITE_MAGIC, sizeof(SQLITE_MAGIC));
            std::memcpy(outPage + 16, plain.data(), plain.size());
            if (std::memcmp(backup, plain.data(), 8) != 0) {
                err = "KGMusicV3.db page1 verification failed";
                return false;
            }
        } else {
            std::vector<UCHAR> plain;
            if (!Aes128CbcDecryptNoPadding(page, KG_DB_PAGE_SIZE, aesKey, aesIv, plain, err)) return false;
            if (plain.size() != KG_DB_PAGE_SIZE) {
                err = "KGMusicV3.db page decrypted size mismatch";
                return false;
            }
            std::memcpy(outPage, plain.data(), plain.size());
        }
    }
    return true;
}

static bool ExtractEKeyFromDb(const std::vector<UCHAR>& db, const std::string& audioHash, std::string& ekey, std::string& err) {
    std::size_t bestLen = 0;
    std::string best;
    for (std::size_t i = 0; i + audioHash.size() <= db.size(); ++i) {
        if (std::memcmp(db.data() + i, audioHash.data(), audioHash.size()) != 0) continue;
        std::size_t start = i + audioHash.size();
        while (start < db.size() && !IsBase64Char(db[start])) ++start;
        std::size_t end = start;
        while (end < db.size() && IsBase64Char(db[end])) ++end;
        const std::size_t len = end > start ? (end - start) : 0;
        if (len >= 64 && (len % 4 == 0) && len > bestLen) {
            bestLen = len;
            best.assign(reinterpret_cast<const char*>(db.data() + start), len);
        }
    }
    if (bestLen == 0) {
        err = "鍦?KGMusicV3.db 涓湭鎵惧埌 EncryptionKey";
        return false;
    }
    ekey = best;
    return true;
}

static bool Base64Decode(const std::string& text, std::vector<UCHAR>& out, std::string& err) {
    DWORD outLen = 0;
    if (!CryptStringToBinaryA(text.data(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64, nullptr, &outLen, nullptr, nullptr)) {
        err = "Base64 闀垮害鎺㈡祴澶辫触";
        return false;
    }
    out.resize(outLen);
    if (!CryptStringToBinaryA(text.data(), static_cast<DWORD>(text.size()), CRYPT_STRING_BASE64, out.data(), &outLen, nullptr, nullptr)) {
        err = "Base64 瑙ｇ爜澶辫触";
        return false;
    }
    out.resize(outLen);
    return true;
}

static inline std::uint32_t TeaRound(std::uint32_t v, std::uint32_t sum, std::uint32_t k1, std::uint32_t k2) {
    return ((v << 4) + k1) ^ (v + sum) ^ ((v >> 5) + k2);
}

static std::uint64_t TeaEcbDecrypt(std::uint64_t value, const std::uint32_t key[4]) {
    std::uint32_t y = static_cast<std::uint32_t>(value >> 32);
    std::uint32_t z = static_cast<std::uint32_t>(value);
    std::uint32_t sum = 0xE3779B90u;
    for (int i = 0; i < 16; ++i) {
        z -= TeaRound(y, sum, key[2], key[3]);
        y -= TeaRound(z, sum, key[0], key[1]);
        sum -= 0x9e3779b9u;
    }
    return (static_cast<std::uint64_t>(y) << 32) | z;
}

static void TeaDecryptRound(UCHAR* plain, const UCHAR* cipher, std::uint64_t& iv1, std::uint64_t& iv2, const std::uint32_t key[4]) {
    const std::uint64_t iv1Next = ReadUInt64BE(cipher);
    const std::uint64_t iv2Next = TeaEcbDecrypt(iv1Next ^ iv2, key);
    const std::uint64_t out = iv2Next ^ iv1;
    iv1 = iv1Next;
    iv2 = iv2Next;
    WriteUInt64BE(plain, out);
}

static bool TeaTcCbcDecrypt(const std::vector<UCHAR>& cipher, const std::uint32_t key[4], std::vector<UCHAR>& plain) {
    if (cipher.size() < 16 || (cipher.size() % 8 != 0)) return false;
    std::uint64_t iv1 = 0, iv2 = 0;
    UCHAR header[16] = { 0 };
    TeaDecryptRound(header, cipher.data(), iv1, iv2, key);
    TeaDecryptRound(header + 8, cipher.data() + 8, iv1, iv2, key);
    const std::size_t hdrSkip = 1 + (header[0] & 7) + 2;
    if (cipher.size() < hdrSkip + 7) return false;
    const std::size_t realLen = cipher.size() - hdrSkip - 7;
    plain.assign(realLen, 0);
    const std::size_t copyLen = std::min<std::size_t>(16 - hdrSkip, realLen);
    if (copyLen > 0) std::memcpy(plain.data(), header + hdrSkip, copyLen);
    if (realLen != copyLen) {
        std::size_t outPos = copyLen;
        const UCHAR* inCipher = cipher.data() + 16;
        for (std::size_t remain = cipher.size() - 24; remain != 0; remain -= 8) {
            UCHAR block[8] = { 0 };
            TeaDecryptRound(block, inCipher, iv1, iv2, key);
            std::memcpy(plain.data() + outPos, block, 8);
            inCipher += 8;
            outPos += 8;
        }
        UCHAR lastBlock[8] = { 0 };
        TeaDecryptRound(lastBlock, inCipher, iv1, iv2, key);
        plain[outPos] = lastBlock[0];
    }
    return true;
}

static std::vector<UCHAR> DecryptEKeyV1(const std::string& ekey) {
    std::string err;
    std::vector<UCHAR> decoded;
    if (!Base64Decode(ekey, decoded, err) || decoded.size() < 8) return {};
    const std::uint32_t teaKey[4] = {
        static_cast<std::uint32_t>(0x69005600u | (decoded[0] << 16) | decoded[1]),
        static_cast<std::uint32_t>(0x46003800u | (decoded[2] << 16) | decoded[3]),
        static_cast<std::uint32_t>(0x2b002000u | (decoded[4] << 16) | decoded[5]),
        static_cast<std::uint32_t>(0x15000b00u | (decoded[6] << 16) | decoded[7]),
    };
    std::vector<UCHAR> body(decoded.begin() + 8, decoded.end());
    std::vector<UCHAR> decBody;
    if (!TeaTcCbcDecrypt(body, teaKey, decBody)) return {};
    std::vector<UCHAR> out(decoded.begin(), decoded.begin() + 8);
    out.insert(out.end(), decBody.begin(), decBody.end());
    return out;
}

static std::vector<UCHAR> DecryptEKeyV2(const std::string& ekey) {
    const std::uint32_t key1[4] = {
        ReadUInt32LE(EKEY_V2_KEY1), ReadUInt32LE(EKEY_V2_KEY1 + 4), ReadUInt32LE(EKEY_V2_KEY1 + 8), ReadUInt32LE(EKEY_V2_KEY1 + 12),
    };
    const std::uint32_t key2[4] = {
        ReadUInt32LE(EKEY_V2_KEY2), ReadUInt32LE(EKEY_V2_KEY2 + 4), ReadUInt32LE(EKEY_V2_KEY2 + 8), ReadUInt32LE(EKEY_V2_KEY2 + 12),
    };
    std::vector<UCHAR> raw(ekey.begin(), ekey.end());
    std::vector<UCHAR> stage1;
    if (!TeaTcCbcDecrypt(raw, key1, stage1)) return {};
    std::vector<UCHAR> stage2;
    if (!TeaTcCbcDecrypt(stage1, key2, stage2)) return {};
    std::string v1Input(stage2.begin(), stage2.end());
    return DecryptEKeyV1(v1Input);
}

static std::vector<UCHAR> DecryptEKey(const std::string& ekey) {
    const std::size_t prefixLen = sizeof(EKEY_V2_PREFIX) - 1;
    if (ekey.size() >= prefixLen && ekey.compare(0, prefixLen, EKEY_V2_PREFIX) == 0) {
        return DecryptEKeyV2(ekey.substr(prefixLen));
    }
    return DecryptEKeyV1(ekey);
}

class Rc4Stream {
public:
    Rc4Stream(const UCHAR* key, std::size_t keyLen) : stateLen_(keyLen), i_(0), j_(0) {
        state_.resize(keyLen);
        for (std::size_t i = 0; i < keyLen; ++i) state_[i] = static_cast<UCHAR>(i);
        for (std::size_t i = 0, j = 0; i < keyLen; ++i) {
            j = (j + state_[i] + key[i]) % keyLen;
            std::swap(state_[i], state_[j]);
        }
    }
    void Derive(UCHAR* output, std::size_t len) {
        for (std::size_t p = 0; p < len; ++p) {
            i_ = (i_ + 1) % stateLen_;
            j_ = (j_ + state_[i_]) % stateLen_;
            std::swap(state_[i_], state_[j_]);
            const std::size_t idx = (state_[i_] + state_[j_]) % stateLen_;
            output[p] ^= state_[idx];
        }
    }
private:
    std::vector<UCHAR> state_;
    std::size_t stateLen_;
    std::size_t i_;
    std::size_t j_;
};

static inline UCHAR RotateLeft8(UCHAR v, std::size_t shift) {
    shift &= 7;
    if (shift == 0) return v;
    return static_cast<UCHAR>((v << shift) | (v >> (8 - shift)));
}

static double QmcHash(const UCHAR* key, std::size_t len) {
    std::uint32_t h = 1;
    for (std::size_t i = 0; i < len; ++i) {
        if (key[i] == 0) continue;
        const std::uint32_t next = static_cast<std::uint32_t>(h * key[i]);
        if (next <= h) break;
        h = next;
    }
    return static_cast<double>(h);
}

static inline std::size_t QmcGetSegmentKey(double keyHash, std::size_t segmentId, UCHAR seed) {
    if (seed == 0) return 0;
    return static_cast<std::size_t>(keyHash / (static_cast<double>(seed) * static_cast<double>(segmentId + 1)) * 100.0);
}

struct QmcContext {
    bool useMap = true;
    std::vector<UCHAR> key;
    std::array<UCHAR, 128> mapKey = { 0 };
    double hash = 0.0;
    std::array<UCHAR, 0x1400 + 512> keyStream = { 0 };
};

static bool BuildQmcContext(const std::vector<UCHAR>& decodedKey, QmcContext& ctx, std::string& err) {
    if (decodedKey.empty()) {
        err = "QMC key 涓虹┖";
        return false;
    }
    ctx.key = decodedKey;
    ctx.useMap = decodedKey.size() < 300;
    if (ctx.useMap) {
        for (std::size_t i = 0; i < ctx.mapKey.size(); ++i) {
            const std::size_t j = (i * i + 71214) % ctx.key.size();
            const std::size_t shift = (j + 4) % 8;
            ctx.mapKey[i] = RotateLeft8(ctx.key[j], shift);
        }
    } else {
        ctx.hash = QmcHash(ctx.key.data(), ctx.key.size());
        Rc4Stream rc4(ctx.key.data(), ctx.key.size());
        rc4.Derive(ctx.keyStream.data(), ctx.keyStream.size());
    }
    return true;
}

static void QmcDecrypt(UCHAR* data, std::size_t len, std::size_t offset, const QmcContext& ctx) {
    if (ctx.useMap) {
        for (std::size_t i = 0; i < len; ++i) {
            const std::size_t idx = (offset <= 0x7FFF) ? offset : (offset % 0x7FFF);
            data[i] ^= ctx.mapKey[idx % ctx.mapKey.size()];
            ++offset;
        }
        return;
    }
    std::size_t pos = 0;
    if (offset < 0x80) {
        const std::size_t processLen = std::min<std::size_t>(len, 0x80 - offset);
        for (std::size_t i = 0; i < processLen; ++i) {
            const std::size_t absOffset = offset;
            const std::size_t idx = QmcGetSegmentKey(ctx.hash, absOffset, ctx.key[absOffset % ctx.key.size()]) % ctx.key.size();
            data[pos + i] ^= ctx.key[idx];
            ++offset;
        }
        pos += processLen;
    }
    while (pos < len) {
        const std::size_t segmentIdx = offset / 0x1400;
        const std::size_t segmentOffset = offset % 0x1400;
        const std::size_t skipLen = QmcGetSegmentKey(ctx.hash, segmentIdx, ctx.key[segmentIdx % ctx.key.size()]) & 0x1FF;
        const std::size_t processLen = std::min<std::size_t>(len - pos, 0x1400 - segmentOffset);
        for (std::size_t i = 0; i < processLen; ++i) {
            data[pos + i] ^= ctx.keyStream[skipLen + segmentOffset + i];
        }
        offset += processLen;
        pos += processLen;
    }
}

static bool DecryptKggFile(const std::string& inputPath, const std::string& dbPath, std::string& outputPath, std::string& err) {
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) {
        err = "鏃犳硶鎵撳紑 kgg 鏂囦欢: " + inputPath;
        return false;
    }

    std::vector<UCHAR> head(0x90, 0);
    in.read(reinterpret_cast<char*>(head.data()), static_cast<std::streamsize>(head.size()));
    if (in.gcount() < 0x48) {
        err = "kgg 澶撮儴澶煭";
        return false;
    }
    const std::uint32_t headerLen = ReadUInt32LE(head.data() + 0x10);
    const std::uint32_t mode = ReadUInt32LE(head.data() + 0x14);
    if (mode != 5) {
        err = "鏆備笉鏀寔鐨?kgg 妯″紡";
        return false;
    }
    const std::uint32_t hashLen = ReadUInt32LE(head.data() + 0x44);
    if (hashLen == 0 || hashLen > 256) {
        err = "kgg hash 闀垮害寮傚父";
        return false;
    }
    if (0x48 + hashLen > head.size()) {
        head.resize(0x48 + hashLen);
        in.clear();
        in.seekg(0, std::ios::beg);
        in.read(reinterpret_cast<char*>(head.data()), static_cast<std::streamsize>(head.size()));
        if (in.gcount() < static_cast<std::streamsize>(head.size())) {
            err = "璇诲彇 kgg 澶撮儴澶辫触";
            return false;
        }
    }
    const std::string audioHash(reinterpret_cast<const char*>(head.data() + 0x48), hashLen);

    if (!FileExists(dbPath)) {
        err = "鎵句笉鍒?KGMusicV3.db: " + dbPath;
        return false;
    }
    std::vector<UCHAR> decDb;
    if (!DecryptKgMusicDatabase(dbPath, decDb, err)) return false;
    std::string ekey;
    if (!ExtractEKeyFromDb(decDb, audioHash, ekey, err)) return false;
    const std::vector<UCHAR> decodedKey = DecryptEKey(ekey);
    if (decodedKey.empty()) {
        err = "EncryptionKey 瑙ｇ爜澶辫触";
        return false;
    }
    QmcContext qmc;
    if (!BuildQmcContext(decodedKey, qmc, err)) return false;

    std::string basePath = RemoveExtension(inputPath);
    std::ofstream out(basePath, std::ios::binary | std::ios::trunc);
    if (!out.is_open()) {
        err = "鍒涘缓杈撳嚭鏂囦欢澶辫触";
        return false;
    }

    in.clear();
    in.seekg(headerLen, std::ios::beg);
    if (!in.good()) {
        err = "Failed to seek to KGG payload";
        out.close();
        DeleteFileA(basePath.c_str());
        return false;
    }

    std::vector<UCHAR> buffer(READ_SIZE, 0);
    std::size_t offset = 0;
    std::string ext = ".bin";
    bool extDetected = false;
    while (!in.eof()) {
        in.read(reinterpret_cast<char*>(buffer.data()), static_cast<std::streamsize>(buffer.size()));
        const std::streamsize got = in.gcount();
        if (got <= 0) break;
        QmcDecrypt(buffer.data(), static_cast<std::size_t>(got), offset, qmc);
        if (!extDetected) {
            ext = DetectAudioExt(buffer.data(), static_cast<std::size_t>(got));
            extDetected = true;
        }
        out.write(reinterpret_cast<const char*>(buffer.data()), got);
        offset += static_cast<std::size_t>(got);
    }
    out.close();
    in.close();

    const std::string finalPath = basePath + ext;
    if (FileExists(finalPath)) {
        DeleteFileA(basePath.c_str());
        err = "杈撳嚭鏂囦欢宸插瓨鍦紝璇峰厛鍒犻櫎: " + finalPath;
        return false;
    }
    if (!MoveFileA(basePath.c_str(), finalPath.c_str())) {
        DeleteFileA(basePath.c_str());
        err = "Failed to rename output file";
        return false;
    }
    outputPath = finalPath;
    return true;
}

static bool ReadKgHead(const std::string& path, KGFileHead& head, std::string& err) {
    HANDLE h = CreateFileA(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
        err = "鏂囦欢鎵撳紑澶辫触: " + path;
        return false;
    }
    const BOOL ok = ReadFile(h, &head, sizeof(head), nullptr, nullptr);
    CloseHandle(h);
    if (!ok) {
        err = "Failed to read file header";
        return false;
    }
    return true;
}

int main(int argc, char* argv[]) {
    if (argc < 2 || argc > 3) {
        std::cout << "Usage: kugou_decrypt.exe <inputfile> [kgg_db_path]\n";
        std::cout << "Example: kugou_decrypt.exe \"song.kgma\"\n";
        std::cout << "Example: kugou_decrypt.exe \"song.kgg\" \"C:\\Users\\<name>\\AppData\\Roaming\\KuGou8\\KGMusicV3.db\"\n";
        return 1;
    }

    const std::string inputPath = argv[1];
    const std::string dbPath = (argc >= 3) ? std::string(argv[2]) : GetDefaultKggDbPath();

    KGFileHead head{};
    std::string err;
    if (!ReadKgHead(inputPath, head, err)) {
        std::cout << err << std::endl;
        return 1;
    }
    if (std::memcmp(head.dwMagic, MAGIC_M1, sizeof(MAGIC_M1)) != 0) {
        std::cout << "鏂囦欢涓嶆槸閰风嫍鍔犲瘑鏂囦欢" << std::endl;
        return 1;
    }

    std::string outputPath;
    bool ok = false;
    if (head.dwFileType == 5) {
        std::cout << "妫€娴嬪埌 KGG 妯″紡锛屽皾璇曢€氳繃 KGMusicV3.db 鑾峰彇瀵嗛挜骞惰В瀵?.." << std::endl;
        ok = DecryptKggFile(inputPath, dbPath, outputPath, err);
    } else {
        ok = DecryptLegacyFile(inputPath, outputPath, err);
    }

    if (!ok) {
        std::cout << "瑙ｅ瘑澶辫触: " << err << std::endl;
        return 1;
    }
    std::cout << "瑙ｅ瘑鎴愬姛: " << outputPath << std::endl;
    return 0;
}
