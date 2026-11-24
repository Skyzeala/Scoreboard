#include "text.h"

#include <string>
#include <cstdint>


#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"





static stbtt_bakedchar cdata[96];   // ASCII 32 ... 127

static const int ATLAS = 512;




std::vector<uint32_t> decodeUtf8(const std::string& s)
{
    std::vector<uint32_t> out;
    for (size_t i = 0; i < s.size();) {
        unsigned char c = s[i];
        int n = c < 0x80 ? 1 : (c >> 5) == 6 ? 2 : (c >> 4) == 14 ? 3 : 4;
        uint32_t cp = n == 1 ? c : c & (0xFF >> (n + 1));
        for (int k = 1; k < n && i + k < s.size(); ++k) 
            cp = (cp << 6) | (s[i + k] & 0x3F);
        out.push_back(cp);
        i += n;
    }
    return out;
}


/*
void drawTextInRect(const std::string& s, const float topx, const float topy, const float botx, const float boty)
{
    FontFace& face = FontManager::get(st.role);
    float w = measureText(s, st.role);

    float x = r.x;
    if (h == HAlign::Center) x = r.x + (r.w - w) / 2;
    else if (h == HAlign::Right) x = r.x + r.w - w;

    // y is down, ascent > 0, descent < 0
    float baseline = r.y;
    if (v == VAlign::Middle) baseline = r.y + r.h / 2 + (face.ascent + face.descent) / 2;
    else if (v == VAlign::Top) baseline = r.y + face.ascent;

    drawTextAt(s, x, baseline, st);
}
*/





void initFont(GLuint &fontTex, const char* path, float pixelHeight)
{
    unsigned char* ttf = new unsigned char[1 << 20];
    FILE* f = fopen(path, "rb");
    if (!f) 
    { 
        std::cout << "Error reading font file!" << std::endl;
        return; 
    }
    fread(ttf, 1, 1 << 20, f);
    fclose(f);

    unsigned char* bitmap = new unsigned char[ATLAS * ATLAS];
    stbtt_BakeFontBitmap(ttf, 0, pixelHeight, bitmap, ATLAS, ATLAS, 32, 96, cdata);

    glGenTextures(1, &fontTex);
    glBindTexture(GL_TEXTURE_2D, fontTex);
    glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS, ATLAS, 0, GL_ALPHA, GL_UNSIGNED_BYTE, bitmap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    delete[] bitmap;
    delete[] ttf;
}


void drawStringU(float x, float y, int windowWidth, int windowHeight, const char* str, const GLuint &fontTex) 
{
    glMatrixMode(GL_PROJECTION);
    glPushMatrix();
    glLoadIdentity();
    glOrtho(0, windowWidth, windowHeight, 0, -1, 1); 

    glMatrixMode(GL_MODELVIEW);
    glPushMatrix();
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBindTexture(GL_TEXTURE_2D, fontTex);

    glBegin(GL_QUADS);
    for (; *str; ++str)
    {
        if (*str < 32) 
            continue;
        stbtt_aligned_quad q;
        stbtt_GetBakedQuad(cdata, ATLAS, ATLAS, *str - 32, &x, &y, &q, 1);
        glTexCoord2f(q.s0, q.t0); glVertex2f(q.x0, q.y0);
        glTexCoord2f(q.s1, q.t0); glVertex2f(q.x1, q.y0);
        glTexCoord2f(q.s1, q.t1); glVertex2f(q.x1, q.y1);
        glTexCoord2f(q.s0, q.t1); glVertex2f(q.x0, q.y1);
    }
    glEnd();

    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();                       // modelview
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}


/*
#include <string_view>

std::u32string decode_utf8(std::string_view input) {
    std::u32string output;
    size_t i = 0;

    while (i < input.size()) {
        uint8_t b0 = static_cast<uint8_t>(input[i]);
        char32_t cp = 0xFFFD; // Replacement character for invalid sequences
        size_t len = 1;

        if ((b0 & 0x80) == 0x00) {
            // 1-byte ASCII: 0xxxxxxx
            cp = b0;
        } else if ((b0 & 0xE0) == 0xC0 && b0 >= 0xC2) {
            // 2-byte sequence: 110xxxxx 10xxxxxx
            len = 2;
            if (i + 1 < input.size()) {
                uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
                if ((b1 & 0xC0) == 0x80) {
                    cp = ((b0 & 0x1F) << 6) | (b1 & 0x3F);
                }
            }
        } else if ((b0 & 0xF0) == 0xE0) {
            // 3-byte sequence: 1110xxxx 10xxxxxx 10xxxxxx
            len = 3;
            if (i + 2 < input.size()) {
                uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
                uint8_t b2 = static_cast<uint8_t>(input[i + 2]);
                bool valid_b1 = (b0 == 0xE0) ? (b1 >= 0xA0 && b1 <= 0xBF) :
                                (b0 == 0xED) ? (b1 >= 0x80 && b1 <= 0x9F) :
                                               ((b1 & 0xC0) == 0x80);
                if (valid_b1 && (b2 & 0xC0) == 0x80) {
                    cp = ((b0 & 0x0F) << 12) | ((b1 & 0x3F) << 6) | (b2 & 0x3F);
                }
            }
        } else if ((b0 & 0xF8) == 0xF0 && b0 <= 0xF4) {
            // 4-byte sequence: 11110xxx 10xxxxxx 10xxxxxx 10xxxxxx
            len = 4;
            if (i + 3 < input.size()) {
                uint8_t b1 = static_cast<uint8_t>(input[i + 1]);
                uint8_t b2 = static_cast<uint8_t>(input[i + 2]);
                uint8_t b3 = static_cast<uint8_t>(input[i + 3]);
                bool valid_b1 = (b0 == 0xF0) ? (b1 >= 0x90 && b1 <= 0xBF) :
                                (b0 == 0xF4) ? (b1 >= 0x80 && b1 <= 0x8F) :
                                               ((b1 & 0xC0) == 0x80);
                if (valid_b1 && (b2 & 0xC0) == 0x80 && (b3 & 0xC0) == 0x80) {
                    cp = ((b0 & 0x07) << 18) | ((b1 & 0x3F) << 12) |
                         ((b2 & 0x3F) << 6)  | (b3 & 0x3F);
                }
            }
        }

        output.push_back(cp);
        i += (cp == 0xFFFD) ? 1 : len;
    }

    return output;
}
*/

