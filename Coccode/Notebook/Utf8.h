#pragma once
#include <string>

// Conversioni minime UTF-8 <-> UTF-32 per il testo del taccuino.
namespace notebook
{
    inline std::u32string fromUtf8(const std::string& text)
    {
        std::u32string out;
        for (std::size_t i = 0; i < text.size();)
        {
            const unsigned char lead = static_cast<unsigned char>(text[i]);
            int extra = 0;
            char32_t code = lead;
            if (lead >= 0xF0 && lead <= 0xF4) { extra = 3; code = lead & 0x07; }
            else if (lead >= 0xE0 && lead < 0xF0) { extra = 2; code = lead & 0x0F; }
            else if (lead >= 0xC2 && lead < 0xE0) { extra = 1; code = lead & 0x1F; }
            else if (lead >= 0x80) { ++i; continue; } // byte non valido
            if (i + extra >= text.size()) break;      // carattere troncato
            bool valid = true;
            for (int k = 1; k <= extra; ++k)
            {
                const unsigned char next = static_cast<unsigned char>(text[i + k]);
                if ((next & 0xC0) != 0x80) { valid = false; break; }
                code = (code << 6) | (next & 0x3F);
            }
            if (valid) out.push_back(code);
            i += valid ? extra + 1 : 1;
        }
        return out;
    }

    inline std::string toUtf8(const std::u32string& text)
    {
        std::string out;
        for (char32_t c : text)
        {
            if (c < 0x80) out.push_back(char(c));
            else if (c < 0x800)
            {
                out.push_back(char(0xC0 | (c >> 6)));
                out.push_back(char(0x80 | (c & 0x3F)));
            }
            else if (c < 0x10000)
            {
                out.push_back(char(0xE0 | (c >> 12)));
                out.push_back(char(0x80 | ((c >> 6) & 0x3F)));
                out.push_back(char(0x80 | (c & 0x3F)));
            }
            else
            {
                out.push_back(char(0xF0 | (c >> 18)));
                out.push_back(char(0x80 | ((c >> 12) & 0x3F)));
                out.push_back(char(0x80 | ((c >> 6) & 0x3F)));
                out.push_back(char(0x80 | (c & 0x3F)));
            }
        }
        return out;
    }
}
