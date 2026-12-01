#include "text.h"

#include <string>
#include <cstdint>
#include <vector>
#include <unordered_map>
#include <map>
#include <memory>
#include <fstream>
#include <iterator>
#include <algorithm>

#define STB_TRUETYPE_IMPLEMENTATION
#include "stb_truetype.h"




static stbtt_bakedchar cdata[96];   // ASCII 32 ... 127

static const int ATLAS = 1024;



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


// Encode one codepoint as UTF-8. Returns the byte count.
int encodeUtf8(unsigned int cp, char out[4])
{
    if (cp < 0x80)    { out[0] = (char)cp; return 1; }
    if (cp < 0x800)   { out[0] = (char)(0xC0 | (cp >> 6));
                        out[1] = (char)(0x80 | (cp & 0x3F)); return 2; }
    if (cp < 0x10000) { out[0] = (char)(0xE0 | (cp >> 12));
                        out[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
                        out[2] = (char)(0x80 | (cp & 0x3F)); return 3; }
    out[0] = (char)(0xF0 | (cp >> 18));
    out[1] = (char)(0x80 | ((cp >> 12) & 0x3F));
    out[2] = (char)(0x80 | ((cp >> 6) & 0x3F));
    out[3] = (char)(0x80 | (cp & 0x3F));
    return 4;
}

// Decodes one UTF-8 character and advances the pointer.
static unsigned int nextCodepoint(const char*& s)
{
    unsigned char c = *s++;
    if (c < 0x80) return c;

    int extra = (c >> 5) == 6 ? 1 : (c >> 4) == 14 ? 2 : 3;
    unsigned int cp = c & (0x3F >> extra);
    while (extra-- > 0 && (*s & 0xC0) == 0x80)
        cp = (cp << 6) | (*s++ & 0x3F);
    return cp;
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





struct FontFile {
    std::vector<unsigned char> data;
    stbtt_fontinfo info;

    bool load(const std::string& path)
    {
        std::ifstream in(path, std::ios::binary);
        if (!in) return false;
        data.assign(std::istreambuf_iterator<char>(in), {});
        return stbtt_InitFont(&info, data.data(), stbtt_GetFontOffsetForIndex(data.data(), 0)) != 0;
    }
};


struct Glyph {
    float u0, v0, u1, v1;     // atlas coordinates
    float x0, y0, x1, y1;     // quad offsets from pen x / baseline (y down)
    float advance;
    int   page;               // which atlas texture
    bool  visible;            // false for spaces etc.
};


class FontFace {
public:
    FontFace(FontFile* f, int pixelHeight) : file(f), px(pixelHeight)
    {
        scale = stbtt_ScaleForPixelHeight(&file->info, (float)px);
        int a, d, g;
        stbtt_GetFontVMetrics(&file->info, &a, &d, &g);
        ascent = a * scale;  descent = d * scale;  lineGap = g * scale;
        newPage();
    }
    ~FontFace() { glDeleteTextures((GLsizei)pages.size(), pages.data()); }
    FontFace(const FontFace&) = delete;               // copying would double-delete the textures
    FontFace& operator=(const FontFace&) = delete;

    const Glyph& glyph(unsigned int cp) {
        auto it = cache.find(cp);
        if (it != cache.end()) return it->second;

        Glyph g{};
        int adv, lsb;
        stbtt_GetCodepointHMetrics(&file->info, cp, &adv, &lsb);
        g.advance = adv * scale;

        int x0, y0, x1, y1;
        stbtt_GetCodepointBitmapBox(&file->info, cp, scale, scale, &x0, &y0, &x1, &y1);
        int w = x1 - x0, h = y1 - y0;

        if (w > 0 && h > 0)
        {
            if (penX + w + 1 > ATLAS) { penX = 0; penY += rowH + 1; rowH = 0; }   // next row
            if (penY + h + 1 > ATLAS) newPage();                                  // page full

            std::vector<unsigned char> bmp(w * h);
            stbtt_MakeCodepointBitmap(&file->info, bmp.data(), w, h, w, scale, scale, cp);

            glBindTexture(GL_TEXTURE_2D, pages.back());
            glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
            glTexSubImage2D(GL_TEXTURE_2D, 0, penX, penY, w, h, GL_ALPHA, GL_UNSIGNED_BYTE, bmp.data());

            g.u0 = (float)penX / ATLAS;        g.v0 = (float)penY / ATLAS;
            g.u1 = (float)(penX + w) / ATLAS;  g.v1 = (float)(penY + h) / ATLAS;
            g.x0 = (float)x0; g.y0 = (float)y0; g.x1 = (float)x1; g.y1 = (float)y1;
            g.page = (int)pages.size() - 1;
            g.visible = true;

            penX += w + 1;
            rowH = std::max(rowH, h);
        }
        return cache.emplace(cp, g).first->second;
    }
    GLuint pageTexture(int page) const { return pages[page]; }

    float ascent, descent, lineGap;

private:
    FontFile* file;
    int px;
    float scale;
    std::vector<GLuint> pages;
    int penX = 0, penY = 0, rowH = 0;
    std::unordered_map<unsigned int, Glyph> cache;

    void newPage()
    {
        std::vector<unsigned char> blank(ATLAS * ATLAS, 0);
        GLuint t;
        glGenTextures(1, &t);
        glBindTexture(GL_TEXTURE_2D, t);
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_ALPHA, ATLAS, ATLAS, 0, GL_ALPHA, GL_UNSIGNED_BYTE, blank.data());
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        pages.push_back(t);
        penX = penY = rowH = 0;
    }
};


std::map<std::string, std::unique_ptr<FontFile>> files;
std::map<std::pair<std::string, int>, std::unique_ptr<FontFace>> faces;

FontFace* face(const std::string& path, int px)
{
    auto key = std::make_pair(path, px);
    auto fit = faces.find(key);
    if (fit != faces.end()) return fit->second.get();

    auto it = files.find(path);
    if (it == files.end())
    {
        auto f = std::make_unique<FontFile>();
        if (!f->load(path))
        {
            std::cout << "Failed to load font: " << path << std::endl;
            f.reset();
        }
        it = files.emplace(path, std::move(f)).first;
    }
    if (!it->second) return nullptr;      // known-bad font

    auto fc = std::make_unique<FontFace>(it->second.get(), px);
    return faces.emplace(key, std::move(fc)).first->second.get();
}




void Text::draw(const std::string& fontPath, int px, float x, float y,
                const std::string& utf8, int winW, int winH, const Color &c)
{
    FontFace* f = face(fontPath, px);
    if (!f) return;

    // pass 1: decode and cache every glyph (texture uploads are illegal inside glBegin)
    std::vector<unsigned int> cps;
    const char* s = utf8.c_str();
    while (*s) cps.push_back(nextCodepoint(s));
    for (unsigned int cp : cps) if (cp >= 32) f->glyph(cp);

    glMatrixMode(GL_PROJECTION);  
    glPushMatrix();  
    glLoadIdentity();
    glOrtho(0, winW, winH, 0, -1, 1);
    glMatrixMode(GL_MODELVIEW);   
    glPushMatrix();  
    glLoadIdentity();

    glEnable(GL_TEXTURE_2D);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor3f(c.r, c.g, c.b);

    int boundPage = -1;
    bool inBegin = false;
    for (unsigned int cp : cps)
    {
        if (cp < 32) continue;
        const Glyph& g = f->glyph(cp);
        if (g.visible)
        {
            if (g.page != boundPage)
            {
                if (inBegin) glEnd();
                glBindTexture(GL_TEXTURE_2D, f->pageTexture(g.page));
                boundPage = g.page;
                glBegin(GL_QUADS);
                inBegin = true;
            }
            glTexCoord2f(g.u0, g.v0); glVertex2f(x + g.x0, y + g.y0);
            glTexCoord2f(g.u1, g.v0); glVertex2f(x + g.x1, y + g.y0);
            glTexCoord2f(g.u1, g.v1); glVertex2f(x + g.x1, y + g.y1);
            glTexCoord2f(g.u0, g.v1); glVertex2f(x + g.x0, y + g.y1);
        }
        x += g.advance;
    }
    if (inBegin) glEnd();

    glDisable(GL_BLEND);
    glDisable(GL_TEXTURE_2D);
    glPopMatrix();
    glMatrixMode(GL_PROJECTION);
    glPopMatrix();
    glMatrixMode(GL_MODELVIEW);
}






