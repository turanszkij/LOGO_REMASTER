#pragma once

typedef signed char        int8_t;
typedef unsigned char      uint8_t;
typedef short              int16_t;
typedef unsigned short     uint16_t;
typedef int                int32_t;
typedef unsigned int       uint32_t;
typedef long long          int64_t;
typedef unsigned long long uint64_t;
typedef unsigned long      size_t;

extern "C" {
void* memset(void* dst, int val, size_t n);
void* memcpy(void* dst, const void* src, size_t n);
void* memmove(void* dst, const void* src, size_t n);
}

inline int c_strlen(const char* s) {
    if (!s) return 0;
    int n = 0;
    while (s[n]) n++;
    return n;
}

inline int c_strcmp(const char* a, const char* b) {
    if (!a && !b) return 0;
    if (!a) return -1;
    if (!b) return 1;
    while (*a && (*a == *b)) { a++; b++; }
    return (uint8_t)*a - (uint8_t)*b;
}

inline bool str_eq(const char* a, const char* b) {
    return c_strcmp(a, b) == 0;
}

inline void c_strcpy(char* dst, int maxLen, const char* src) {
    if (maxLen <= 0) return;
    if (!src) { dst[0] = 0; return; }
    int i = 0;
    while (src[i] && i < maxLen - 1) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = 0;
}

inline void c_strcat(char* dst, int maxLen, const char* src) {
    if (maxLen <= 0 || !src) return;
    int len = c_strlen(dst);
    int i = 0;
    while (src[i] && len + i < maxLen - 1) {
        dst[len + i] = src[i];
        i++;
    }
    dst[len + i] = 0;
}

inline int parse_int(const char* s, int fallback = 0) {
    if (!s) return fallback;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (!*s) return fallback;
    int sign = 1;
    if (*s == '-') { sign = -1; s++; }
    else if (*s == '+') { s++; }
    bool any = false;
    int val = 0;
    while (*s >= '0' && *s <= '9') {
        val = val * 10 + (*s - '0');
        any = true;
        s++;
    }
    return any ? val * sign : fallback;
}

inline float parse_float(const char* s, float fallback = 0.0f) {
    if (!s) return fallback;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    if (!*s) return fallback;
    float sign = 1.0f;
    if (*s == '-') { sign = -1.0f; s++; }
    else if (*s == '+') { s++; }
    bool any = false;
    float val = 0.0f;
    while (*s >= '0' && *s <= '9') {
        val = val * 10.0f + (float)(*s - '0');
        any = true;
        s++;
    }
    if (*s == '.' || *s == ',') {
        s++;
        float frac = 0.1f;
        while (*s >= '0' && *s <= '9') {
            val += (float)(*s - '0') * frac;
            frac *= 0.1f;
            any = true;
            s++;
        }
    }
    return any ? val * sign : fallback;
}

inline bool parse_bool(const char* s) {
    if (!s) return false;
    while (*s == ' ' || *s == '\t' || *s == '\r' || *s == '\n') s++;
    return (*s == 't' || *s == 'T' || *s == '1');
}

struct StrBuf {
    char* data;
    int cap;
    int len;

    StrBuf(char* buf, int capacity) : data(buf), cap(capacity), len(0) {
        if (cap > 0) data[0] = 0;
    }

    void clear() {
        len = 0;
        if (cap > 0) data[0] = 0;
    }

    void add_char(char c) {
        if (len + 1 < cap) {
            data[len++] = c;
            data[len] = 0;
        }
    }

    void add(const char* s) {
        if (!s) return;
        while (*s && len + 1 < cap) {
            data[len++] = *s++;
        }
        if (cap > 0) data[len] = 0;
    }

    void add_int(int v) {
        char tmp[16];
        int n = 0;
        if (v == 0) {
            add_char('0');
            return;
        }
        unsigned int uv;
        if (v < 0) {
            add_char('-');
            uv = (unsigned int)(-(int64_t)v);
        } else {
            uv = (unsigned int)v;
        }
        while (uv > 0 && n < 15) {
            tmp[n++] = (char)('0' + (uv % 10));
            uv /= 10;
        }
        for (int i = n - 1; i >= 0; i--) add_char(tmp[i]);
    }

    void add_float(float v, int decimals = 3) {
        if (v < 0.0f) {
            add_char('-');
            v = -v;
        }
        int ip = (int)v;
        add_int(ip);
        if (decimals > 0) {
            add_char('.');
            float frac = v - (float)ip;
            for (int i = 0; i < decimals; i++) {
                frac *= 10.0f;
                int d = (int)frac;
                if (d < 0) d = 0;
                if (d > 9) d = 9;
                add_char((char)('0' + d));
                frac -= (float)d;
            }
        }
    }

    void add_bool(bool b) {
        add(b ? "True" : "False");
    }

    void add_line(const char* s = "") {
        add(s);
        add_char('\n');
    }

    void add_int_line(int v) {
        add_int(v);
        add_char('\n');
    }

    const char* c_str() const { return data; }
};

struct LineReader {
    const char* buf;
    int len;
    int pos;

    LineReader(const char* data, int length) : buf(data), len(length), pos(0) {
        // Strip UTF-8 BOM if present
        if (len >= 3 && (uint8_t)buf[0] == 0xEF && (uint8_t)buf[1] == 0xBB && (uint8_t)buf[2] == 0xBF) {
            pos = 3;
        }
    }

    bool eof() const { return pos >= len; }

    bool read_line(char* out, int outCap) {
        if (pos >= len) {
            if (outCap > 0) out[0] = 0;
            return false;
        }
        int n = 0;
        while (pos < len) {
            char c = buf[pos++];
            if (c == '\n') break;
            if (c == '\r') {
                if (pos < len && buf[pos] == '\n') pos++;
                break;
            }
            if (n < outCap - 1) out[n++] = c;
        }
        if (outCap > 0) out[n] = 0;
        return true;
    }
};

struct Rng {
    uint32_t state;
    void seed(uint32_t s) { state = s ? s : 0x12345678u; }
    uint32_t next_u32() {
        uint32_t x = state;
        x ^= x << 13;
        x ^= x >> 17;
        x ^= x << 5;
        state = x;
        return x;
    }
    // Matches C# Random.Next(maxValue) -> [0, maxValue)
    int next(int maxValue) {
        if (maxValue <= 0) return 0;
        return (int)(next_u32() % (uint32_t)maxValue);
    }
    // Matches C# Random.Next(minValue, maxValue) -> [minValue, maxValue)
    int next(int minValue, int maxValue) {
        if (maxValue <= minValue) return minValue;
        return minValue + (int)(next_u32() % (uint32_t)(maxValue - minValue));
    }
};
