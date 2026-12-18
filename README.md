# Frozinha

Uma borboleta azul espalha partículas que se transformam em um buquê de lírios rosa, rosas e folhas. As pétalas se abrem, o buquê gira e a câmera se aproxima das gotas de orvalho. De perto, dá para ver os caracteres que formam cada superfície.

![Da borboleta e das primeiras partículas até o lírio aberto](assets/previa.jpg)

## Baixar e abrir

| Sistema | Download da v1.0.0 | Como abrir |
| --- | --- | --- |
| Windows 10 ou 11, x64 | [Frozinha.exe](https://github.com/Mikaziel/fro/releases/download/v1.0.0/Frozinha.exe) | Dê dois cliques no executável. |
| macOS 11 ou posterior, Apple Silicon (M1 ou mais recente) | [Frozinha-macOS-arm64.zip](https://github.com/Mikaziel/fro/releases/download/v1.0.0/Frozinha-macOS-arm64.zip) | Descompacte o ZIP e dê dois cliques em `Frozinha.app`. |

A animação começa ao abrir a janela. Depois do download, funciona offline, sem instalar Python, bibliotecas ou compiladores.

**Na primeira abertura**, o sistema pode mostrar um aviso. O app para Mac tem assinatura local e não foi autenticado pela Apple. O executável para Windows não tem certificado de distribuição. Confira a origem na [release oficial](https://github.com/Mikaziel/fro/releases/tag/v1.0.0). Se surgir um aviso, consulte as orientações da [Apple](https://support.apple.com/pt-br/102445) ou da [Microsoft](https://learn.microsoft.com/pt-br/windows/security/operating-system-security/virus-and-threat-protection/microsoft-defender-smartscreen/).

## Controles

- **Clique na animação** ou pressione **Espaço** para ver a formação do buquê de novo.
- Pressione **Esc** para fechar.

Depois da abertura, a rotação e a aproximação se repetem automaticamente.

## Desenvolvimento

O renderizador em C++17 projeta superfícies 3D em uma grade de caracteres. A animação usa o tempo decorrido para manter a velocidade mesmo quando a taxa de quadros varia. As janelas usam AppKit no macOS e Win32 no Windows.

Na raiz do repositório, com as ferramentas de linha de comando do Xcode no Mac, use os seguintes alvos do Make.

| Comando | Resultado |
| --- | --- |
| `make mac` | Gera o aplicativo Apple Silicon e o ZIP em `dist/`, com assinatura local. |
| `make windows` | Compila `dist/Frozinha.exe` com MinGW-w64 para x64. O ImageMagick regenera o ícone se o PNG mudar. |
| `make check` | Percorre um ciclo, verifica o reinício e mede a renderização. |
| `./build/preview 0 2.4 5 12.2` | Após `make check`, exporta quatro quadros em formato PPM para `build/`. |

O [workflow de Windows](.github/workflows/windows.yml) também compila com o Visual C++ em x64, testa a renderização, abre a janela, envia os comandos de reinício e fechamento e disponibiliza o executável do teste.

## Créditos

A referência visual é [Lilyum Buketi, de Halil Çolak](https://halilcolak.vercel.app/kaynak-kodlar/lilyum-buketi). O Frozinha tem uma implementação própria em C++17, com modelos paramétricos, partículas e uma fonte de caracteres desenhada para a animação. O [ícone de lírio rosa](assets/lirio.png) foi gerado para este projeto com a ferramenta de imagens do ChatGPT.
