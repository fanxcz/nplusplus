// Optional zlib runtime loaded dynamically; no build-time zlib headers or
// link dependency are required. The public N++ wrapper transports compressed
// bytes as lowercase hexadecimal because N++ strings are UTF-8 C strings.

struct NppZlibApi {
    using CompressBound = unsigned long (*)(unsigned long);
    using Compress2 = int (*)(unsigned char*, unsigned long*,
                               const unsigned char*, unsigned long, int);
    using Uncompress = int (*)(unsigned char*, unsigned long*,
                               const unsigned char*, unsigned long);

    void* handle = nullptr;
    CompressBound compressBound = nullptr;
    Compress2 compress2 = nullptr;
    Uncompress uncompress = nullptr;
};

static NppZlibApi gNppZlib;

static bool npp_load_zlib_runtime() {
    if (gNppZlib.compressBound && gNppZlib.compress2 && gNppZlib.uncompress)
        return true;

#if defined(_WIN32)
    const char* candidates[] = {"zlib1.dll", "zlib.dll"};
    HMODULE module = nullptr;
    for (const char* name : candidates) {
        module = LoadLibraryA(name);
        if (module)
            break;
    }
    if (!module)
        return false;
    gNppZlib.handle = module;
    gNppZlib.compressBound = reinterpret_cast<NppZlibApi::CompressBound>(
        GetProcAddress(module, "compressBound"));
    gNppZlib.compress2 = reinterpret_cast<NppZlibApi::Compress2>(
        GetProcAddress(module, "compress2"));
    gNppZlib.uncompress = reinterpret_cast<NppZlibApi::Uncompress>(
        GetProcAddress(module, "uncompress"));
#elif defined(__APPLE__)
    const char* candidates[] = {"libz.1.dylib", "libz.dylib",
                                "/usr/lib/libz.1.dylib"};
    void* module = nullptr;
    for (const char* name : candidates) {
        module = dlopen(name, RTLD_LAZY | RTLD_LOCAL);
        if (module)
            break;
    }
    if (!module)
        return false;
    gNppZlib.handle = module;
    gNppZlib.compressBound =
        reinterpret_cast<NppZlibApi::CompressBound>(dlsym(module, "compressBound"));
    gNppZlib.compress2 =
        reinterpret_cast<NppZlibApi::Compress2>(dlsym(module, "compress2"));
    gNppZlib.uncompress =
        reinterpret_cast<NppZlibApi::Uncompress>(dlsym(module, "uncompress"));
#else
    const char* candidates[] = {"libz.so.1", "libz.so"};
    void* module = nullptr;
    for (const char* name : candidates) {
        module = dlopen(name, RTLD_LAZY | RTLD_LOCAL);
        if (module)
            break;
    }
    if (!module)
        return false;
    gNppZlib.handle = module;
    gNppZlib.compressBound =
        reinterpret_cast<NppZlibApi::CompressBound>(dlsym(module, "compressBound"));
    gNppZlib.compress2 =
        reinterpret_cast<NppZlibApi::Compress2>(dlsym(module, "compress2"));
    gNppZlib.uncompress =
        reinterpret_cast<NppZlibApi::Uncompress>(dlsym(module, "uncompress"));
#endif

    return gNppZlib.compressBound && gNppZlib.compress2 && gNppZlib.uncompress;
}

static int npp_zlib_hex_value(unsigned char ch) {
    if (ch >= '0' && ch <= '9')
        return ch - '0';
    if (ch >= 'a' && ch <= 'f')
        return ch - 'a' + 10;
    if (ch >= 'A' && ch <= 'F')
        return ch - 'A' + 10;
    return -1;
}

bool npp_zlib_available() {
    return npp_load_zlib_runtime();
}

// Compresses UTF-8 text with the zlib wrapper and returns lowercase hex.
// Supported levels: -1 (zlib default), or 0..9. Empty string means failure.
char* npp_zlib_compress_hex(const char* text, int64_t level) {
    if (!text || level < -1 || level > 9 || !npp_load_zlib_runtime())
        return nx_strdup("");

    const size_t input_size = std::strlen(text);
    constexpr size_t kMaxInput = 16u * 1024u * 1024u;
    if (input_size > kMaxInput ||
        !npp_string_valid_utf8(text) ||
        input_size > static_cast<size_t>(std::numeric_limits<unsigned long>::max()))
        return nx_strdup("");

    const unsigned long source_size = static_cast<unsigned long>(input_size);
    const unsigned long bound = gNppZlib.compressBound(source_size);
    if (bound > static_cast<unsigned long>(kMaxInput * 2u))
        return nx_strdup("");

    std::vector<unsigned char> compressed(static_cast<size_t>(bound));
    unsigned long compressed_size = bound;
    const int result = gNppZlib.compress2(
        compressed.data(), &compressed_size,
        reinterpret_cast<const unsigned char*>(text),
        source_size, static_cast<int>(level));
    if (result != 0)
        return nx_strdup("");

    static constexpr char kHex[] = "0123456789abcdef";
    std::string hex;
    hex.reserve(static_cast<size_t>(compressed_size) * 2u);
    for (unsigned long i = 0; i < compressed_size; ++i) {
        const unsigned char value = compressed[static_cast<size_t>(i)];
        hex.push_back(kHex[value >> 4]);
        hex.push_back(kHex[value & 15]);
    }
    return nx_strdup(hex.c_str());
}

// Checked decompression for UTF-8 text. max_output must be 1..16 MiB.
// Binary payloads and embedded NUL are rejected because N++ strings cannot
// represent arbitrary byte buffers.
bool npp_zlib_decompress_hex_checked(const char* encoded,
                                     int64_t max_output,
                                     char** out) {
    if (!out)
        return false;
    *out = nullptr;
    if (!encoded || max_output <= 0 || max_output > 16 * 1024 * 1024 ||
        !npp_load_zlib_runtime())
        return false;

    const size_t encoded_size = std::strlen(encoded);
    if (encoded_size == 0 || (encoded_size & 1u) != 0 ||
        encoded_size > 32u * 1024u * 1024u)
        return false;

    std::vector<unsigned char> compressed(encoded_size / 2u);
    for (size_t i = 0; i < compressed.size(); ++i) {
        const int hi = npp_zlib_hex_value(static_cast<unsigned char>(encoded[i * 2u]));
        const int lo = npp_zlib_hex_value(static_cast<unsigned char>(encoded[i * 2u + 1u]));
        if (hi < 0 || lo < 0)
            return false;
        compressed[i] = static_cast<unsigned char>((hi << 4) | lo);
    }

    std::vector<unsigned char> plain(static_cast<size_t>(max_output) + 1u, 0);
    unsigned long plain_size = static_cast<unsigned long>(max_output);
    const int result = gNppZlib.uncompress(
        plain.data(), &plain_size, compressed.data(),
        static_cast<unsigned long>(compressed.size()));
    if (result != 0 || plain_size > static_cast<unsigned long>(max_output))
        return false;

    plain[static_cast<size_t>(plain_size)] = 0;
    if (std::memchr(plain.data(), 0, static_cast<size_t>(plain_size)) != nullptr)
        return false;
    const char* text = reinterpret_cast<const char*>(plain.data());
    if (!npp_string_valid_utf8(text))
        return false;

    char* copy = static_cast<char*>(nx_managed_alloc(static_cast<size_t>(plain_size) + 1u));
    if (!copy)
        return false;
    std::memcpy(copy, plain.data(), static_cast<size_t>(plain_size));
    copy[plain_size] = 0;
    *out = copy;
    return true;
}

char* npp_zlib_decompress_hex(const char* encoded, int64_t max_output) {
    char* out = nullptr;
    if (!npp_zlib_decompress_hex_checked(encoded, max_output, &out))
        return nx_strdup("");
    return out;
}
