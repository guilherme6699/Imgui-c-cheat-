<div align="center">

<img src="assets/overlay-dark.png" alt="Nexys External" width="860">

# Nexys External

**Overlay desktop minimalista em C++17 + Dear ImGui + DirectX 11**

Interface escura, sem bordas e com transparência real por pixel — feita para rodar como uma janela flutuante sempre no topo do Windows.

[![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)](https://isocpp.org/)
[![DirectX 11](https://img.shields.io/badge/DirectX-11-107C10?logo=windows&logoColor=white)](https://learn.microsoft.com/windows/win32/direct3d11/atoc-dx-graphics-overview)
[![Dear ImGui](https://img.shields.io/badge/Dear%20ImGui-1.91.8-E34F26)](https://github.com/ocornut/imgui)
[![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6?logo=windows&logoColor=white)](https://www.microsoft.com/windows)
[![Licença](https://img.shields.io/badge/licen%C3%A7a-MIT-22c55e)](LICENSE)

[**Demonstração**](#demonstração) · [**Recursos**](#recursos) · [**Compilação**](#compilação) · [**Controles**](#controles) · [**Estrutura**](#estrutura-do-projeto)

</div>

---

## Sobre

**Nexys External** é um overlay desktop nativo escrito em **C++17** e desenhado inteiramente com **Dear ImGui** sobre **DirectX 11**. A janela usa `WS_POPUP`, cantos arredondados, sombra suave e **alpha pré-multiplicado via DirectComposition**, o que permite transparência real por pixel ao redor do painel.

O projeto é uma vitrine de UI/UX: sidebar, busca global, grades de cards, toggles, sliders, dropdowns, color picker, presets e animações curtas — tudo desenhado à mão, sem bibliotecas de interface externas.

> **Projeto de interface/demonstração.** Não injeta código, não acessa memória de jogos e não se comunica com FiveM, Rockstar ou qualquer jogo. Os nomes de funções existem apenas para compor o protótipo visual.

---

## Demonstração

<p align="center">
  <a href="assets/rocket_overlay_minimal.mp4">
    <img src="assets/demo.gif" alt="Prévia animada do Nexys External" width="820">
  </a>
</p>

<p align="center">
  <sub>Clique na prévia para assistir ao vídeo completo (<code>assets/rocket_overlay_minimal.mp4</code>).</sub>
</p>

| Fundo escuro | Fundo claro |
| :---: | :---: |
| <img src="assets/overlay-dark.png" alt="Overlay sobre fundo escuro" width="430"> | <img src="assets/overlay-white.png" alt="Overlay sobre fundo claro" width="430"> |

---

## Recursos

### Interface

- **Sidebar completa** com marca, menu (Profile, Controls, Appearance), categorias de funções (Aim, ESP, Player, Players, Exploit, Config) e Settings fixado no rodapé.
- **Top bar contextual** que mostra a seção ativa e mantém o campo de busca à direita.
- **Busca global funcional**: filtra funções de todas as categorias por grupo/rótulo, ignorando maiúsculas e acentos. Limpar o campo volta para a grade atual.
- **Quatro cards por categoria**, com padding interno consistente para os widgets não encostarem nas bordas.
- **Profile com predefinições**: salve um snapshot das opções ativas, veja a lista de presets e aplique/remova com um clique. Salvar com o mesmo nome sobrescreve a predefinição.

### Widgets desenhados à mão

- Toggles animados, sliders com preenchimento e thumb, dropdowns com popup, inputs de texto, color picker, pills de status, sparkline de frame time e botões de ação.
- Hover, foco e transições suaves entre **150–250 ms**.
- Cursor do sistema preservado ao arrastar a janela e ao manipular sliders.

### Janela e composição

- `WS_POPUP` sem barra de título, borda, botões de minimizar/maximizar/fechar.
- **Transparência real por pixel** (`DXGI_ALPHA_MODE_PREMULTIPLIED` + DirectComposition).
- Sem entrada na barra de tarefas e no Alt+Tab (`WS_EX_TOOLWINDOW`).
- Sempre no topo (`WS_EX_TOPMOST`), tamanho fixo e sempre expandida.
- **DPI aware (Per-Monitor V2)**, com escala calculada no boot.
- Fechamento apenas pelo botão **ENCERRAR NEXYS** em Settings; `Alt+F4`, `SC_CLOSE`, minimizar, maximizar e restaurar são bloqueados no `WndProc`.

---

## Requisitos

- **Windows 10/11 x64**
- **Visual Studio** com a carga de trabalho *Desenvolvimento para desktop com C++*
- **Windows SDK** (testado com `10.0.26100.0`)
- **GPU com DirectX 11** (há fallback para WARP em VMs/RDP)
- **Toolset v145** (Visual Studio 18). No Visual Studio 2022, use `v143` — veja [Personalização](#personalização).

O repositório já inclui o **Dear ImGui 1.91.8** e as fontes (Inter + Font Awesome); não há dependências externas para baixar.

---

## Compilação

### Pelo Visual Studio

1. Abra `NexysExternal.sln`.
2. Selecione **Release** e **x64**.
3. `Build > Build Solution` (`Ctrl+Shift+B`).

### Pela linha de comando

No **Developer PowerShell for VS**, dentro da pasta do projeto:

```powershell
msbuild NexysExternal.sln /m /p:Configuration=Release /p:Platform=x64
```

Exemplo com o caminho completo do MSBuild (Visual Studio 18 Community):

```powershell
& "C:\Program Files\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe" `
  NexysExternal.sln /m /p:Configuration=Release /p:Platform=x64
```

O executável é gerado em:

```
x64\Release\Nexys.exe
```

O pós-build copia automaticamente `fonts\Inter-Variable.ttf` e `fonts\fa-solid-900.ttf` para `x64\Release\fonts\`.

<details>
<summary><strong>Build Debug</strong></summary>

```powershell
msbuild NexysExternal.sln /m /p:Configuration=Debug /p:Platform=x64
```

Saída: `x64\Debug\Nexys.exe`.

</details>

---

## Execução

```powershell
.\x64\Release\Nexys.exe
```

O overlay é centralizado na área de trabalho, fica sempre no topo, começa com fade-in e abre na página **Home / aba Player**.

---

## Controles

| Ação | Como |
| --- | --- |
| Navegar entre seções | Sidebar: Profile, Controls, Appearance |
| Trocar de categoria | Sidebar → seção **FUNÇÕES**: Aim, ESP, Player, Players, Exploit, Config |
| Buscar funções | Campo no topo direito: digite parte do nome e a página vira a lista de resultados |
| Salvar predefinição | Profile → digite um nome → **Salvar Predefinição** |
| Aplicar / remover predefinição | Profile → lista **Predefinições salvas** → **Aplicar** ou **Remover** |
| Mover a janela | Arraste qualquer área **vazia** do painel (sidebar, cards ou fundo) |
| Interagir com cards | Clique em toggles, sliders, dropdowns e campos de texto |
| **Fechar o overlay** | Settings → botão vermelho **ENCERRAR NEXYS** |

- O arraste usa o cursor real do sistema e **não altera o cursor**.
- Sliders também mantêm a seta padrão: arrastar a bolinha ou clicar na trilha ajusta o valor.
- A janela não entra na barra de tarefas nem no Alt+Tab.
- Não há redimensionamento: o tamanho é fixo e o layout é sempre expandido (`NoCollapse`, `NoTitleBar`, `NoResize`, `NoScrollbar`).

---

## Estrutura do projeto

```
NexysExternal.sln
NexysExternal.vcxproj
app.manifest                     DPI awareness / compatibilidade
LICENSE                          licença MIT
THIRD_PARTY_NOTICES.md           créditos de terceiros
assets/
  demo.gif                       prévia animada para o README
  overlay-dark.png               screenshot sobre fundo escuro
  overlay-white.png              screenshot sobre fundo claro
  rocket_overlay_minimal.mp4     vídeo de demonstração
fonts/                           Inter + Font Awesome 6 (copiadas no build)
include/
  app/Application.h              ciclo de vida do app
  app/D3D11Renderer.h            device, swap chain e DirectComposition
  app/OverlayWindow.h            janela WS_POPUP, drag e fechamento explícito
  config/Config.h                constantes de layout (design units)
  config/State.h                 estado da UI / settings / presets
  ui/Interface.h                 layout principal, páginas e abas
  ui/Theme.h                     paleta, fontes, escala e animação
  ui/Widgets.h                   widgets desenhados à mão
src/
  main.cpp                       WinMain
  app/Application.cpp            DPI, ImGui, loop de mensagens/render
  app/D3D11Renderer.cpp          criação e apresentação dos frames
  app/OverlayWindow.cpp          WndProc, drag, bloqueio de atalhos do sistema
  config/State.cpp               estado global
  ui/Interface.cpp               sidebar, topbar, cards e páginas
  ui/Theme.cpp                   paleta, estilos e carregamento de fontes
  ui/Widgets.cpp                 cards, toggles, sliders, dropdowns, inputs
ImGui/                           Dear ImGui 1.91.8 + backends Win32/DX11
```

### Pipeline de renderização

1. `Application::Initialize` calcula a escala DPI, cria a janela, o renderer e o contexto ImGui.
2. `D3D11Renderer` cria o device D3D11, uma swap chain `CreateSwapChainForComposition` com alpha pré-multiplicado e a árvore de DirectComposition ligada ao `HWND`.
3. A cada frame: `BeginFrame` limpa o back buffer para transparente, o ImGui desenha a interface e `EndFrame` apresenta com `Present(1, 0)`.
4. O `WndProc` repassa a entrada ao ImGui e filtra comandos de sistema que poderiam fechar/minimizar a janela.

---

## Detalhes técnicos

- **Alpha pré-multiplicado + DirectComposition** entregam transparência por pixel, sombra e cantos arredondados sem janela em camadas.
- **Per-Monitor V2**: o layout é multiplicado por `ui::Px()` a partir da escala calculada no boot.
- **Paleta neutra** (`#0C0C0C`, `#101010`, `#141414`, `#232323`, `#E8E8E8`, `#7A7A7A`), sem desvio azulado.
- **Estado das funções** em armazenamento chave/valor (`Settings::features`) com mapas de toggles, valores, escolhas e cores.
- **Presets em memória**: cada predefinição guarda um snapshot de toggles, sliders, escolhas e cores. O armazenamento é volátil — reinicia com o app.
- **Transições**: sidebar, toggles, sliders, indicador de aba e troca de conteúdo, com durações entre 150–250 ms. A transição de página afeta apenas a área de conteúdo; sidebar, topbar e painel permanecem estáveis.
- **Drag sem cursor especial**: botão esquerdo lido com `GetAsyncKeyState`, deslocamento com `GetCursorPos` e movimento com `SetWindowPos`; só inicia em áreas vazias com o ImGui sem item ativo/hover e sem popup aberto.
- **Fechamento explícito**: `WM_CLOSE`, `SC_CLOSE`, `Alt+F4` e comandos de janela são bloqueados; apenas a ação de Settings libera o `DestroyWindow`.

---

## Personalização

| O quê | Onde |
| --- | --- |
| Cores / paleta | `src/ui/Theme.cpp` → `MakePalette()` |
| Tamanho do painel, sidebar, topbar, gaps | `include/config/Config.h` |
| Valores iniciais (toggles, sliders, textos) | `include/config/State.h` |
| Labels, páginas e conteúdo dos cards | `src/ui/Interface.cpp` |
| Look dos widgets | `src/ui/Widgets.cpp` |
| Animações (durações/easing) | `src/ui/Theme.cpp` e chamadas `AnimTo`/`AnimHover` |

Para usar outro toolset no Visual Studio 2022, edite `NexysExternal.vcxproj`:

```xml
<PlatformToolset>v143</PlatformToolset>
```

ou em `Properties > General > Platform Toolset`.

---

## Solução de problemas

| Sintoma | Causa provável / solução |
| --- | --- |
| `MSB8020` / toolset não encontrado | Instale o toolset correspondente ou use `v143` |
| Ícones aparecem como quadrados | `fonts\fa-solid-900.ttf` ausente ao lado do `.exe` |
| App abre, mas fica invisível | Verifique o DirectComposition; em RDP/VM o fallback WARP é usado |
| Nada acontece ao clicar | O overlay é sempre topmost; execute sem outro app também topmost sobre ele |
| Fundo com tom azulado | Deixe **Opacidade da superfície** em 100% em Appearance; abaixo disso o desktop aparece de leve atrás do painel |
| SmartScreen bloqueia | Build local sem assinatura; use **Executar assim mesmo** |

---

## Limitações

- As áreas transparentes ao redor do painel ainda fazem parte da janela e capturam o mouse (não há click-through por pixel).
- O app é uma demonstração de UI: nenhum estado é salvo entre execuções.
- Não há suporte a múltiplos monitores com escalas diferentes em tempo real — a escala é calculada no boot para o monitor primário.
- O vídeo de demonstração é um asset do repositório e não faz parte do executável.

---

## Aviso

Este projeto é uma **demonstração de interface gráfica** para fins de estudo. Ele **não** injeta código, **não** acessa memória de processos de jogos e **não** oferece qualquer vantagem em jogos. Nomes de funções e categorias são apenas conteúdo visual de um protótipo. Marcas e nomes citados pertencem aos seus respectivos proprietários.

---

## Créditos e licença

- [Dear ImGui](https://github.com/ocornut/imgui) 1.91.8 — MIT
- [Inter](https://rsms.me/inter/) — SIL Open Font License 1.1
- [Font Awesome Free 6](https://fontawesome.com/) — CC BY 4.0 (ícones) / SIL OFL 1.1 (fonte)
- Vídeo de demonstração fornecido pelo autor do projeto

O código deste repositório está sob a licença **MIT**. Veja [`LICENSE`](LICENSE) e [`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md) para os detalhes.

---

<div align="center">
  <sub>Se este projeto te ajudou ou inspirou, deixe uma ⭐ no repositório.</sub>
</div>
