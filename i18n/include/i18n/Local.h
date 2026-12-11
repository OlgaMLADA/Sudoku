#pragma once
#include <string>
#include <map>
#include <vector>

class Local {
public:
    enum class Lang { RU, EN };

    static Local& instance();
    void setLang(Lang l);
    Lang getLang() const;

    const std::string& tr(const std::string& key) const;
    std::string fmt(const std::string& key, const std::vector<std::string>& args = {}) const;

private:
    Local();
    Lang m_lang;
    std::map<std::string, std::string> m_ru;
    std::map<std::string, std::string> m_en;
};

// Удобные обертки для перевода
inline std::string T(const std::string& key) { return Local::instance().tr(key); }
inline std::string T(const std::string& key, const std::vector<std::string>& args) { return Local::instance().fmt(key, args); }