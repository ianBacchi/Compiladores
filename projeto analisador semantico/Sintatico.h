#ifndef SINTATICO_H
#define SINTATICO_H

#include <iostream>
#include <memory>
#include <string>

#include "Lexico.h"
#include "Token.h"
#include "AST.h"

class ErroSintatico {};

class Sintatico {
private:
    Lexico &lex;
    Token *atual;
    Token *seguinte;
    int erros;
    int ultimaLinha;
    std::unique_ptr<AstPrograma> raiz;

    void buscarSeguinte() {
        if (!seguinte) seguinte = lex.proximoToken();
    }

    void avancar() {
        if (atual->tipo == "EOF") return;
        ultimaLinha = atual->linha;
        delete atual;
        atual = seguinte;
        seguinte = lex.proximoToken();
    }

    bool eh(const std::string &tipo) const { return atual->tipo == tipo; }

    bool ehInicioComando() const {
        return eh("Var") || eh("PCLer") || eh("PCImprimir") ||
               eh("PCSe") || eh("PCEnqto") || eh("PCIni");
    }

    bool ehRelacional() const {
        return eh("OpRelMenor") || eh("OpRelMenorIgual") ||
               eh("OpRelMaior") || eh("OpRelMaiorIgual") ||
               eh("OpRelIgual") || eh("OpRelDif");
    }

    bool ehBooleano() const { return eh("OpBoolE") || eh("OpBoolOu"); }

    void reportar(const std::string &esperado) {
        if (eh("ErroLexico") || eh("EOF")) return;
        erros++;
        std::cerr << "Erro sintatico na linha " << atual->linha
                  << ": esperado " << esperado << " antes de " << atual->tipo
                  << " \"" << atual->lexema << "\"" << std::endl;
    }

    void erro(const std::string &esperado) {
        reportar(esperado);
        throw ErroSintatico();
    }

    void consumir(const std::string &tipo, const std::string &descricao) {
        if (!eh(tipo)) erro(descricao);
        avancar();
    }

    void descartarLinha() {
        while (!eh("EOF") && !eh("PCFim") && !eh("PCSenao") &&
               atual->linha == ultimaLinha) avancar();
    }

    void sincronizarComando() {
        descartarLinha();
        while (!eh("EOF") && !ehInicioComando() && !eh("PCFim") && !eh("PCSenao"))
            avancar();
    }

    void sincronizarDeclaracao() {
        descartarLinha();
        while (!eh("EOF") && !eh("Var") && !eh("Delim") && !ehInicioComando())
            avancar();
    }

    void secao(const std::string &palavra, const std::string &nome) {
        consumir("Delim", "delimitador ':'");
        consumir(palavra, "palavra-chave " + nome);
    }

    void programa() {
        secao("PCDec", "DEC");
        listaDeclaracoes();
        secao("PCProg", "PROG");

        while (!eh("EOF")) {
            if (!ehInicioComando()) {
                reportar("comando");
                avancar();
                continue;
            }
            try {
                raiz->comandos.push_back(comando());
            } catch (ErroSintatico &) {
                sincronizarComando();
            }
        }
    }

    void listaDeclaracoes() {
        while (eh("Var")) {
            try {
                raiz->declaracoes.push_back(declaracao());
            } catch (ErroSintatico &) {
                sincronizarDeclaracao();
            }
        }
    }

    std::unique_ptr<AstDeclaracao> declaracao() {
        std::string nome = atual->lexema;
        int linha = atual->linha;
        consumir("Var", "variavel");
        consumir("Delim", "delimitador ':'");
        Tipo tipo = Tipo::INVALIDO;
        if (eh("PCInt")) tipo = Tipo::INTEGER;
        else if (eh("PCReal")) tipo = Tipo::FLOAT;
        else erro("tipo INT ou REAL");
        avancar();
        return std::unique_ptr<AstDeclaracao>(new AstDeclaracao(linha, nome, tipo));
    }

    std::unique_ptr<AstArith> fatorAritmetico() {
        int linha = atual->linha;
        if (eh("NumInt")) {
            std::string texto = atual->lexema;
            avancar();
            return std::unique_ptr<AstArith>(new AstLitInt(linha, texto));
        }
        if (eh("NumReal")) {
            std::string texto = atual->lexema;
            avancar();
            return std::unique_ptr<AstArith>(new AstLitReal(linha, texto));
        }
        if (eh("Cadeia")) {
            std::string texto = atual->lexema;
            avancar();
            return std::unique_ptr<AstArith>(new AstLitCadeia(linha, texto));
        }
        if (eh("Var")) {
            std::string nome = atual->lexema;
            avancar();
            return std::unique_ptr<AstArith>(new AstVarExpr(linha, nome));
        }
        if (eh("OpAritSoma") || eh("OpAritSub")) {
            std::string op = atual->lexema;
            avancar();
            return std::unique_ptr<AstArith>(new AstUnario(linha, op, fatorAritmetico()));
        }
        if (eh("AbrePar")) {
            avancar();
            std::unique_ptr<AstArith> interno = expressaoAritmetica();
            consumir("FechaPar", "')'");
            return interno;
        }
        erro("numero, variavel ou '('");
        return std::unique_ptr<AstArith>(new AstLitInt(linha, "0"));
    }

    std::unique_ptr<AstArith> termoAritmetico() {
        std::unique_ptr<AstArith> esquerda = fatorAritmetico();
        while (eh("OpAritMult") || eh("OpAritDiv")) {
            int linha = atual->linha;
            std::string op = atual->lexema;
            avancar();
            std::unique_ptr<AstArith> direita = fatorAritmetico();
            esquerda.reset(new AstBinario(linha, op, std::move(esquerda), std::move(direita)));
        }
        return esquerda;
    }

    std::unique_ptr<AstArith> expressaoAritmetica() {
        std::unique_ptr<AstArith> esquerda = termoAritmetico();
        while (eh("OpAritSoma") || eh("OpAritSub")) {
            int linha = atual->linha;
            std::string op = atual->lexema;
            avancar();
            std::unique_ptr<AstArith> direita = termoAritmetico();
            esquerda.reset(new AstBinario(linha, op, std::move(esquerda), std::move(direita)));
        }
        return esquerda;
    }

    std::unique_ptr<AstRel> termoRelacional() {
        if (eh("AbrePar")) {
            int linha = atual->linha;
            avancar();
            std::unique_ptr<AstArith> esquerda = expressaoAritmetica();
            if (ehRelacional()) {
                std::string op = atual->lexema;
                avancar();
                std::unique_ptr<AstArith> direita = expressaoAritmetica();
                std::unique_ptr<AstRel> resultado(
                    new AstComparacao(linha, op, std::move(esquerda), std::move(direita)));
                while (ehBooleano()) {
                    std::string opBool = atual->lexema;
                    avancar();
                    std::unique_ptr<AstRel> direitaRel = termoRelacional();
                    resultado.reset(new AstRelBooleana(linha, opBool,
                                                       std::move(resultado),
                                                       std::move(direitaRel)));
                }
                consumir("FechaPar", "')'");
                return resultado;
            }
            consumir("FechaPar", "')'");
            if (!ehRelacional()) erro("operador relacional");
            std::string op = atual->lexema;
            avancar();
            std::unique_ptr<AstArith> direita = expressaoAritmetica();
            return std::unique_ptr<AstRel>(
                new AstComparacao(linha, op, std::move(esquerda), std::move(direita)));
        }

        int linha = atual->linha;
        std::unique_ptr<AstArith> esquerda = expressaoAritmetica();
        if (!ehRelacional())
            return std::unique_ptr<AstRel>(new AstRelArith(linha, std::move(esquerda)));
        std::string op = atual->lexema;
        avancar();
        std::unique_ptr<AstArith> direita = expressaoAritmetica();
        return std::unique_ptr<AstRel>(
            new AstComparacao(linha, op, std::move(esquerda), std::move(direita)));
    }

    std::unique_ptr<AstRel> expressaoRelacional() {
        std::unique_ptr<AstRel> esquerda = termoRelacional();
        while (ehBooleano()) {
            int linha = atual->linha;
            std::string op = atual->lexema;
            avancar();
            std::unique_ptr<AstRel> direita = termoRelacional();
            esquerda.reset(new AstRelBooleana(linha, op, std::move(esquerda), std::move(direita)));
        }
        return esquerda;
    }

    std::unique_ptr<AstSubAlgoritmo> subAlgoritmo() {
        int linha = atual->linha;
        consumir("PCIni", "palavra-chave INI");
        std::unique_ptr<AstSubAlgoritmo> bloco(new AstSubAlgoritmo(linha));
        if (!ehInicioComando()) erro("comando");
        while (ehInicioComando()) {
            try {
                bloco->comandos.push_back(comando());
            } catch (ErroSintatico &) {
                sincronizarComando();
            }
        }
        consumir("PCFim", "palavra-chave FIM");
        return bloco;
    }

    std::unique_ptr<AstSubAlgoritmo> blocoDoComando() {
        if (eh("PCIni")) return subAlgoritmo();
        std::unique_ptr<AstSubAlgoritmo> bloco(new AstSubAlgoritmo(atual->linha));
        bloco->comandos.push_back(comando());
        return bloco;
    }

    std::unique_ptr<AstComando> comando() {
        int linha = atual->linha;
        if (eh("Var")) {
            std::string destino = atual->lexema;
            avancar();
            consumir("Atrib", "atribuicao ':='");
            std::unique_ptr<AstArith> expr = expressaoAritmetica();
            return std::unique_ptr<AstComando>(new AstAtribuicao(linha, destino, std::move(expr)));
        }
        if (eh("PCLer")) {
            avancar();
            std::string nome = atual->lexema;
            consumir("Var", "variavel");
            return std::unique_ptr<AstComando>(new AstEntrada(linha, nome));
        }
        if (eh("PCImprimir")) {
            avancar();
            if (eh("Var")) {
                std::string nome = atual->lexema;
                avancar();
                return std::unique_ptr<AstComando>(new AstSaida(linha, nome, false));
            }
            if (eh("Cadeia")) {
                std::string cadeia = atual->lexema;
                AstSaida *saida = new AstSaida(linha, "", true);
                saida->cadeia = cadeia;
                avancar();
                return std::unique_ptr<AstComando>(saida);
            }
            erro("variavel ou cadeia");
        }
        if (eh("PCSe")) {
            avancar();
            std::unique_ptr<AstRel> cond = expressaoRelacional();
            consumir("PCEntao", "palavra-chave ENTAO");
            std::unique_ptr<AstSubAlgoritmo> entao = blocoDoComando();
            std::unique_ptr<AstSubAlgoritmo> senao;
            if (eh("PCSenao")) {
                avancar();
                senao = blocoDoComando();
            }
            return std::unique_ptr<AstComando>(
                new AstCondicao(linha, std::move(cond), std::move(entao), std::move(senao)));
        }
        if (eh("PCEnqto")) {
            avancar();
            std::unique_ptr<AstRel> cond = expressaoRelacional();
            if (eh("PCEntao")) avancar();
            std::unique_ptr<AstSubAlgoritmo> bloco = blocoDoComando();
            return std::unique_ptr<AstComando>(
                new AstRepeticao(linha, std::move(cond), std::move(bloco)));
        }
        if (eh("PCIni")) {
            std::unique_ptr<AstSubAlgoritmo> bloco = subAlgoritmo();
            return std::unique_ptr<AstComando>(bloco.release());
        }
        erro("comando");
        return std::unique_ptr<AstComando>(new AstEntrada(linha, ""));
    }

public:
    Sintatico(Lexico &lex)
        : lex(lex), atual(nullptr), seguinte(nullptr), erros(0),
          ultimaLinha(1), raiz(new AstPrograma()) {}

    ~Sintatico() {
        delete atual;
        delete seguinte;
    }

    int analisar() {
        atual = lex.proximoToken();
        buscarSeguinte();
        programa();
        return erros;
    }

    const AstPrograma *ast() const { return raiz.get(); }
};

#endif
