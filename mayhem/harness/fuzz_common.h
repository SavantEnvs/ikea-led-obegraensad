#pragma once
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>

// URL query decoding as ESPAsyncWebServer does it for GET parameters: split on '&',
// first '=' separates name and value, '+' is a space, %XX is a byte.
inline std::string url_decode(const std::string &in)
{
  std::string out;
  for (size_t i = 0; i < in.size(); i++)
  {
    char c = in[i];
    if (c == '+')
      out += ' ';
    else if (c == '%' && i + 2 < in.size() + 0 && isxdigit((unsigned char)in[i + 1]) &&
             isxdigit((unsigned char)in[i + 2]))
    {
      out += (char)strtol(in.substr(i + 1, 2).c_str(), nullptr, 16);
      i += 2;
    }
    else
      out += c;
  }
  return out;
}

inline std::map<std::string, std::string> parse_query(const uint8_t *data, size_t size)
{
  std::map<std::string, std::string> params;
  std::string q(reinterpret_cast<const char *>(data), size);
  size_t pos = 0;
  while (pos <= q.size())
  {
    size_t amp = q.find('&', pos);
    if (amp == std::string::npos)
      amp = q.size();
    std::string pair = q.substr(pos, amp - pos);
    if (!pair.empty())
    {
      size_t eq = pair.find('=');
      std::string name = url_decode(pair.substr(0, eq));
      std::string value = eq == std::string::npos ? std::string() : url_decode(pair.substr(eq + 1));
      // the server keeps the first occurrence for arg()
      params.emplace(name, value);
    }
    pos = amp + 1;
  }
  return params;
}
