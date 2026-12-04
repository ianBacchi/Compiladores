#ifndef TABELA_SIMBOLOS_H
#define TABELA_SIMBOLOS_H

#include <map>
#include <string>
#include "Simbolo.h"

class TabelaSimbolos {
private:
    std::map<std::string, Simbolo> simbolos;

public:
    bool existe(const std::string &nome) const {
        return simbolos.find(nome) != simbolos.end();
    }

    bool inserir(const Simbolo &simbolo) {
        if (existe(simbolo.nome)) return false;
        simbolos[simbolo.nome] = simbolo;
        return true;
    }

    const Simbolo *consultar(const std::string &nome) const {
        std::map<std::string, Simbolo>::const_iterator it = simbolos.find(nome);
        return it == simbolos.end() ? nullptr : &it->second;
    }

    Tipo tipoDe(const std::string &nome) const {
        const Simbolo *simbolo = consultar(nome);
        return simbolo ? simbolo->tipo : Tipo::INVALIDO;
    }
};

#endif
