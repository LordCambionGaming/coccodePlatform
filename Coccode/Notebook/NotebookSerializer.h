#pragma once
#include "Notebook.h"
#include <string>

// Testo del taccuino dentro il salvataggio della partita.
//   taccuino 1
//   pagine <numero> <corrente>
//   pagina <carta>
//   testo <riga> <testo UTF-8>
//   tratto <colore> <n> x y x y ...
//   fine
namespace notebook
{
    std::string serialize(const Notebook& book);
    // Cerca il blocco "taccuino 1" in data. Se manca (salvataggi vecchi)
    // o e' rovinato, tiene solo quello che si legge bene.
    Notebook deserialize(const std::string& data);
}
