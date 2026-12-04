#ifndef AST_H
#define AST_H

#include <memory>
#include <string>
#include <vector>

enum class Tipo {
    INTEGER,
    FLOAT,
    CADEIA,
    BOOLEANO,
    INVALIDO
};

struct AstNo {
    int linha;
    AstNo(int linha = 0) : linha(linha) {}
    virtual ~AstNo() {}
};

struct AstArith : AstNo {
    AstArith(int linha) : AstNo(linha) {}
    virtual ~AstArith() {}
};

struct AstLitInt : AstArith {
    std::string texto;
    AstLitInt(int linha, const std::string &texto) : AstArith(linha), texto(texto) {}
};

struct AstLitReal : AstArith {
    std::string texto;
    AstLitReal(int linha, const std::string &texto) : AstArith(linha), texto(texto) {}
};

struct AstLitCadeia : AstArith {
    std::string texto;
    AstLitCadeia(int linha, const std::string &texto) : AstArith(linha), texto(texto) {}
};

struct AstVarExpr : AstArith {
    std::string nome;
    AstVarExpr(int linha, const std::string &nome) : AstArith(linha), nome(nome) {}
};

struct AstUnario : AstArith {
    std::string operador;
    std::unique_ptr<AstArith> operando;
    AstUnario(int linha, const std::string &op, std::unique_ptr<AstArith> operando)
        : AstArith(linha), operador(op), operando(std::move(operando)) {}
};

struct AstBinario : AstArith {
    std::string operador;
    std::unique_ptr<AstArith> esquerda;
    std::unique_ptr<AstArith> direita;
    AstBinario(int linha, const std::string &op, std::unique_ptr<AstArith> esquerda,
               std::unique_ptr<AstArith> direita)
        : AstArith(linha), operador(op), esquerda(std::move(esquerda)),
          direita(std::move(direita)) {}
};

struct AstRel : AstNo {
    AstRel(int linha) : AstNo(linha) {}
    virtual ~AstRel() {}
};

struct AstRelArith : AstRel {
    std::unique_ptr<AstArith> expressao;
    AstRelArith(int linha, std::unique_ptr<AstArith> expressao)
        : AstRel(linha), expressao(std::move(expressao)) {}
};

struct AstComparacao : AstRel {
    std::string operador;
    std::unique_ptr<AstArith> esquerda;
    std::unique_ptr<AstArith> direita;
    AstComparacao(int linha, const std::string &op, std::unique_ptr<AstArith> esquerda,
                  std::unique_ptr<AstArith> direita)
        : AstRel(linha), operador(op), esquerda(std::move(esquerda)),
          direita(std::move(direita)) {}
};

struct AstRelBooleana : AstRel {
    std::string operador;
    std::unique_ptr<AstRel> esquerda;
    std::unique_ptr<AstRel> direita;
    AstRelBooleana(int linha, const std::string &op, std::unique_ptr<AstRel> esquerda,
                   std::unique_ptr<AstRel> direita)
        : AstRel(linha), operador(op), esquerda(std::move(esquerda)),
          direita(std::move(direita)) {}
};

struct AstComando : AstNo {
    AstComando(int linha) : AstNo(linha) {}
    virtual ~AstComando() {}
};

struct AstDeclaracao : AstNo {
    std::string nome;
    Tipo tipo;
    AstDeclaracao(int linha, const std::string &nome, Tipo tipo)
        : AstNo(linha), nome(nome), tipo(tipo) {}
};

struct AstAtribuicao : AstComando {
    std::string destino;
    std::unique_ptr<AstArith> expressao;
    AstAtribuicao(int linha, const std::string &destino, std::unique_ptr<AstArith> expressao)
        : AstComando(linha), destino(destino), expressao(std::move(expressao)) {}
};

struct AstEntrada : AstComando {
    std::string nome;
    AstEntrada(int linha, const std::string &nome) : AstComando(linha), nome(nome) {}
};

struct AstSaida : AstComando {
    std::string nome;
    std::string cadeia;
    bool ehCadeia;
    AstSaida(int linha, const std::string &nome, bool ehCadeia)
        : AstComando(linha), nome(nome), ehCadeia(ehCadeia) {}
};

struct AstSubAlgoritmo : AstComando {
    std::vector<std::unique_ptr<AstComando> > comandos;
    AstSubAlgoritmo(int linha) : AstComando(linha) {}
};

struct AstCondicao : AstComando {
    std::unique_ptr<AstRel> condicao;
    std::unique_ptr<AstSubAlgoritmo> entao;
    std::unique_ptr<AstSubAlgoritmo> senao;
    AstCondicao(int linha, std::unique_ptr<AstRel> condicao,
                std::unique_ptr<AstSubAlgoritmo> entao,
                std::unique_ptr<AstSubAlgoritmo> senao)
        : AstComando(linha), condicao(std::move(condicao)), entao(std::move(entao)),
          senao(std::move(senao)) {}
};

struct AstRepeticao : AstComando {
    std::unique_ptr<AstRel> condicao;
    std::unique_ptr<AstSubAlgoritmo> bloco;
    AstRepeticao(int linha, std::unique_ptr<AstRel> condicao,
                 std::unique_ptr<AstSubAlgoritmo> bloco)
        : AstComando(linha), condicao(std::move(condicao)), bloco(std::move(bloco)) {}
};

struct AstPrograma : AstNo {
    std::vector<std::unique_ptr<AstDeclaracao> > declaracoes;
    std::vector<std::unique_ptr<AstComando> > comandos;
    AstPrograma() : AstNo(1) {}
};

#endif
