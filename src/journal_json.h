#pragma once
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>
namespace edworld {
  namespace journal_json
    {
    struct value_t
      {
      enum struct kind_e : std::uint8_t
        {
        null,
        boolean,
        number,
        string,
        array,
        object
        };
      kind_e kind{kind_e::null};
      bool boolean{};
      double number{};
      std::string text;
      ///\brief an array's items, or an object's member values (their names in keys, same order)
      std::vector<value_t> items;
      std::vector<std::string> keys;

      [[nodiscard]]
      auto get(std::string_view key) const noexcept -> value_t const *
        {
        for(std::size_t i{}; i != keys.size() and i != items.size(); ++i)
          if(keys[i] == key)
            return &items[i];
        return nullptr;
        }

      [[nodiscard]]
      auto str(std::string_view key) const noexcept -> std::string_view
        {
        value_t const * v{get(key)};
        return v and v->kind == kind_e::string ? std::string_view{v->text} : std::string_view{};
        }

      [[nodiscard]]
      auto num(std::string_view key) const noexcept -> double
        {
        value_t const * v{get(key)};
        return v and v->kind == kind_e::number ? v->number : 0.0;
        }
      };

    struct reader_t
      {
      std::string_view text;
      std::size_t at{};

      auto space() noexcept -> void
        {
        while(at < text.size() and (text[at] == ' ' or text[at] == '\t' or text[at] == '\r' or text[at] == '\n'))
          ++at;
        }

      auto literal(std::string_view word) noexcept -> bool
        {
        if(text.substr(at, word.size()) != word)
          return false;
        at += word.size();
        return true;
        }

      static auto put_utf8(std::string & out, std::uint32_t c) -> void
        {
        if(c < 0x80u)
          out += static_cast<char>(c);
        else if(c < 0x800u)
          {
          out += static_cast<char>(0xc0u | (c >> 6));
          out += static_cast<char>(0x80u | (c & 0x3fu));
          }
        else if(c < 0x10000u)
          {
          out += static_cast<char>(0xe0u | (c >> 12));
          out += static_cast<char>(0x80u | ((c >> 6) & 0x3fu));
          out += static_cast<char>(0x80u | (c & 0x3fu));
          }
        else
          {
          out += static_cast<char>(0xf0u | (c >> 18));
          out += static_cast<char>(0x80u | ((c >> 12) & 0x3fu));
          out += static_cast<char>(0x80u | ((c >> 6) & 0x3fu));
          out += static_cast<char>(0x80u | (c & 0x3fu));
          }
        }

      auto hex4(std::uint32_t & c) noexcept -> bool
        {
        if(at + 4u > text.size())
          return false;
        c = 0u;
        for(int i{}; i != 4; ++i)
          {
          char const h{text[at++]};
          c <<= 4;
          if(h >= '0' and h <= '9')
            c |= static_cast<std::uint32_t>(h - '0');
          else if(h >= 'a' and h <= 'f')
            c |= static_cast<std::uint32_t>(h - 'a' + 10);
          else if(h >= 'A' and h <= 'F')
            c |= static_cast<std::uint32_t>(h - 'A' + 10);
          else
            return false;
          }
        return true;
        }

      auto string(std::string & out) -> bool
        {
        if(at >= text.size() or text[at] != '"')
          return false;
        ++at;
        while(at < text.size())
          {
          char const c{text[at++]};
          if(c == '"')
            return true;
          if(c != '\\')
            {
            out += c;
            continue;
            }
          if(at >= text.size())
            return false;
          switch(char const e{text[at++]}; e)
            {
            case '"': case '\\': case '/': out += e; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            case 'u':
              {
              std::uint32_t code{};
              if(not hex4(code))
                return false;
              if(code >= 0xd800u and code < 0xdc00u and literal("\\u"))
                {
                std::uint32_t low{};
                if(not hex4(low) or low < 0xdc00u or low >= 0xe000u)
                  return false;
                code = 0x10000u + ((code - 0xd800u) << 10) + (low - 0xdc00u);
                }
              put_utf8(out, code);
              break;
              }
            default: return false;
            }
          }
        return false;
        }

      auto value(value_t & v, int depth) -> bool
        {
        if(depth > 16)
          return false;
        space();
        if(at >= text.size())
          return false;
        char const c{text[at]};
        if(c == '{')
          {
          v.kind = value_t::kind_e::object;
          ++at;
          space();
          if(at < text.size() and text[at] == '}')
            return ++at, true;
          for(;;)
            {
            space();
            std::string key;
            if(not string(key))
              return false;
            space();
            if(at >= text.size() or text[at++] != ':')
              return false;
            value_t member;
            if(not value(member, depth + 1))
              return false;
            v.keys.push_back(std::move(key));
            v.items.push_back(std::move(member));
            space();
            if(at >= text.size())
              return false;
            if(text[at] == ',')
              {
              ++at;
              continue;
              }
            return text[at++] == '}';
            }
          }
        if(c == '[')
          {
          v.kind = value_t::kind_e::array;
          ++at;
          space();
          if(at < text.size() and text[at] == ']')
            return ++at, true;
          for(;;)
            {
            value_t item;
            if(not value(item, depth + 1))
              return false;
            v.items.push_back(std::move(item));
            space();
            if(at >= text.size())
              return false;
            if(text[at] == ',')
              {
              ++at;
              continue;
              }
            return text[at++] == ']';
            }
          }
        if(c == '"')
          {
          v.kind = value_t::kind_e::string;
          return string(v.text);
          }
        if(literal("true") or literal("false"))
          {
          v.kind = value_t::kind_e::boolean;
          v.boolean = text[at - 1] == 'e' and text[at - 2] == 'u';
          return true;
          }
        if(literal("null"))
          return true;
        // a number: strtod on a bounded copy, the text is not NUL-terminated
        std::size_t const start{at};
        while(at < text.size() and (std::strchr("+-.eE", text[at]) or (text[at] >= '0' and text[at] <= '9')))
          ++at;
        if(at == start or at - start > 64)
          return false;
        char digits[72]{};
        std::memcpy(digits, text.data() + start, at - start);
        char * end{};
        v.kind = value_t::kind_e::number;
        v.number = std::strtod(digits, &end);
        return end == digits + (at - start);
        }
      };

    ///\brief false when the text is not one JSON value
    inline auto parse(std::string_view text, value_t & out) -> bool
      {
      reader_t r{text};
      if(not r.value(out, 0))
        return false;
      r.space();
      return r.at == text.size();
      }
    }  // namespace journal_json
}
