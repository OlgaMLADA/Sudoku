#include "i18n/Local.h"

Local& Local::instance() {
    static Local inst;
    return inst;
}

Local::Local() : m_lang(Lang::RU) {
    m_ru = {
        { "gui.title", "Судоку" },{ "gui.newGame", "Новая игра" },
        { "gui.hint", "Подсказка" },{ "gui.check", "Проверить" },{ "gui.solve", "Решение" },
        { "gui.status.new", "Новая игра. Сложность: {0}" },
        { "gui.status.rule", "Нарушение правил!" },
        { "gui.status.ok", "Всё верно" },{ "gui.status.errors", "Ошибок: {0}" },
        { "gui.status.solved", "Поздравляем! Судоку решено!" },
        { "gui.status.hint", "Подсказка: {0},{1} -> {2}" },
        { "gui.waiting", "Ожидание сервера..." },
        { "gui.error", "Ошибка: {0}" }
    };
    m_en = {
        { "gui.title", "Sudoku" },{ "gui.newGame", "New Game" },
        { "gui.hint", "Hint" },{ "gui.check", "Check" },{ "gui.solve", "Solve" },
        { "gui.status.new", "New game. Difficulty: {0}" },
        { "gui.status.rule", "Rule violation!" },
        { "gui.status.ok", "All good" },{ "gui.status.errors", "Errors: {0}" },
        { "gui.status.solved", "Congratulations! Sudoku solved!" },
        { "gui.status.hint", "Hint: {0},{1} -> {2}" },
        { "gui.waiting", "Waiting for server..." },
        { "gui.error", "Error: {0}" }
    };
}

void Local::setLang(Lang l) { m_lang = l; }
Local::Lang Local::getLang() const { return m_lang; }

const std::string& Local::tr(const std::string& key) const {
    const auto& table = (m_lang == Lang::RU) ? m_ru : m_en;
    auto it = table.find(key);
    return (it != table.end()) ? it->second : key;
}

std::string Local::fmt(const std::string& key, const std::vector<std::string>& args) const {
    std::string s = tr(key);
    for (size_t i = 0; i < args.size(); ++i) {
        std::string token = "{" + std::to_string(i) + "}";
        size_t pos = s.find(token);
        if (pos != std::string::npos) s.replace(pos, token.length(), args[i]);
    }
    return s;
}