#pragma once
#include <string>
#include <vector>
#include <algorithm>

// Inventario del livello: oggetti trovati esplorando, da usare dopo
// nello stesso livello (trova -> abbina -> usa -> il mondo cambia).
// Niente task isolate: ogni oggetto ha un posto preciso dove serve.
struct Inventory
{
    std::vector<std::string> items;

    void add(const std::string& id) { if (!has(id)) items.push_back(id); }
    bool has(const std::string& id) const
    {
        return std::find(items.begin(), items.end(), id) != items.end();
    }
    bool use(const std::string& id)
    {
        auto it = std::find(items.begin(), items.end(), id);
        if (it == items.end()) return false;
        items.erase(it);
        return true;
    }
    // Combinazione: due oggetti diventano uno nuovo (es. semi + sacco = esca).
    bool combine(const std::string& a, const std::string& b, const std::string& result)
    {
        if (!has(a) || !has(b)) return false;
        use(a); use(b); add(result);
        return true;
    }
};
