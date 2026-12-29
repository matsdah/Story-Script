[![CI](https://github.com/matsdah/StoryScript/actions/workflows/pipeline.yaml/badge.svg?branch=development)](https://github.com/matsdah/StoryScript/actions/workflows/pipeline.yaml)

# StoryScript

Un lenguaje para escribir **novelas visuales**, con un compilador que revisa tu historia y un reproductor que la ejecuta.

![Una partida de El farol del bosque, la historia de demostración, en el reproductor de StoryScript](docs/player.gif)

```story
character "Aria" as aria color #FF5733;

scene "Inicio" {
    aria "El camino se divide.";
    choice {
        "Ir por lo seguro"  { goto "Pueblo"; }
        "Entrar a la cueva" { goto "Cueva"; }
    }
}

scene "Pueblo" { aria "Una sabia elección."; end; }
scene "Cueva"  { aria "Valiente, pero arriesgado."; end; }
```

- **Escribí** historias con caminos alternativos, personajes, decisiones, variables, condiciones, imágenes y sonido.
- **Compilalas** con Flex y Bison. El análisis semántico detecta errores como saltar a una escena que no existe.
- **Jugalas** en un reproductor hecho con Raylib, que lee el JSON generado.

Trabajo Práctico Especial de Teoría de Lenguajes y Autómatas, [ITBA](https://www.itba.edu.ar/) (Instituto Tecnológico de Buenos Aires).

---

## Contenido

- [Inicio rápido](#inicio-rápido)
- [Arquitectura del proyecto](#arquitectura-del-proyecto)
- [Compilar y ejecutar](#compilar-y-ejecutar)
- [Tests](#tests)
- [Entorno de desarrollo con Docker](#entorno-de-desarrollo-con-docker)
- [Integración continua](#integración-continua)
- [Problemas frecuentes](#problemas-frecuentes)

En páginas aparte:

- [Referencia del lenguaje](docs/lenguaje.md)
- [Esquema del JSON de salida](docs/json.md)
- Informes del trabajo práctico: [primera entrega](docs/informes/primer-entregable.pdf) y [tercera entrega](docs/informes/tercer-entregable.pdf)

---

## Inicio rápido

Tres comandos para pasar del código a una novela visual jugable:

```bash
# 1. Compilar el compilador y el reproductor
src/main/bash/build.sh

# 2. Compilar una historia a .build/story.json
src/main/bash/run.sh examples/demo.story

# 3. Jugar la historia compilada
src/main/bash/play.sh
```

La historia de demostración, *El farol del bosque*, tiene tres finales y usa **todas las construcciones del lenguaje**. Está en `examples/demo.story`, y sus personajes y recursos se cargan desde `examples/elenco.story`. Para escribir la tuya, seguí con la [referencia del lenguaje](docs/lenguaje.md).

---

## Arquitectura del proyecto

### Etapas del compilador

| Etapa | Herramienta o módulo | Responsabilidad |
|-------|---------------|----------------|
| **Análisis léxico** | Flex (`FlexPatterns.l`) | Reconoce palabras clave, identificadores, cadenas, operadores, colores y comentarios. Admite `load "archivo"` para incluir otros archivos. |
| **Análisis sintáctico** | Bison (`BisonGrammar.y`) | Arma el AST a partir de los tokens. Usa un push parser, interfaz pura y reglas `%destructor` para liberar memoria. |
| **Análisis semántico** | `SemanticAnalyzer.c` | Detecta personajes, recursos o escenas sin declarar, declaraciones duplicadas, tipos incompatibles y destinos de `goto` inválidos. |
| **Generación de código** | `Generator.c` | Recorre el AST y genera `.build/story.json`. |

### Reproductor

| Módulo | Archivo | Responsabilidad |
|--------|------|----------------|
| **Punto de entrada** | `player/PlayerEntryPoint.c` | Inicia la ventana y el audio de Raylib, atiende la entrada y cierra todo en el orden correcto. |
| **Vista** | `player/view/StoryView.c` | Dibuja la portada, los diálogos, las decisiones y el final. |
| **Texto** | `player/view/TextLayout.c` | Parte los textos en renglones según el ancho disponible. |
| **Cargador** | `player/runtime/StoryLoader.c` | Convierte `story.json` en un modelo en memoria (`Story`, `Scene`, `Statement`, etc.). |
| **Evaluador de expresiones** | `player/runtime/ExpressionEvaluator.c` | Evalúa expresiones enteras y condiciones con los valores actuales de las variables. |
| **Motor** | `player/runtime/Engine.c` | Avanza la historia con una máquina de estados y una pila de contextos. Resuelve diálogos, decisiones, `if/else`, `goto`, `set` y los comandos multimedia. |
| **Parser de JSON** | `player/vendor/cJSON.c` | Biblioteca con licencia MIT incluida en el repositorio, sin descargas externas. |

### Carpetas principales

```
src/main/c/
  EntryPoint.c                    # Punto de entrada del compilador
  frontend/
    lexical-analysis/             # Scanner de Flex y sus acciones
    syntactic-analysis/           # Gramática de Bison y construcción del AST
    semantic-analysis/            # Validador semántico
  backend/
    code-generation/              # Generador de JSON
  player/
    PlayerEntryPoint.c            # Punto de entrada del reproductor
    runtime/
      StoryLoader.c               # JSON → modelo en memoria
      ExpressionEvaluator.c       # Evaluador de expresiones y condiciones
      Engine.c                    # Máquina de estados de la historia
    view/
      StoryView.c                 # Todo lo que ve el lector
      TextLayout.c                # Corte de renglones
    vendor/
      cJSON.c / cJSON.h           # Parser de JSON incluido

src/main/resources/fonts/         # Tipografía Alegreya (licencia OFL)

src/test/
  c/accept/                       # Tests de integración que deben compilar
  c/reject/                       # Tests de integración que deben fallar
  c/player/                       # Prueba de guardar y cargar partidas
  assets/                         # Imágenes y audios de la demostración y los tests, con sus generadores

docs/                             # Referencia del lenguaje, esquema del JSON e informes

examples/
  demo.story                      # El farol del bosque, la historia de demostración
  elenco.story                    # Sus personajes y recursos
```

---

## Compilar y ejecutar

### Requisitos

- **Docker** (recomendado, para compilar siempre en el mismo entorno)
- O bien, sin Docker: `gcc`, `g++`, `bison`, `flex`, `cmake`, `make`, `git`
- Solo funciona en **Linux, WSL o Docker** (Raylib, GCC y AddressSanitizer)

### Compilar el proyecto

```bash
# Compilación limpia: borra las fuentes generadas, las regenera y compila
src/main/bash/build.sh
```

- Siempre borra `FlexScanner.*` y `BisonParser.*` antes de llamar a CMake.
- CMake ejecuta **Bison antes que Flex**, porque Flex se invoca con `--bison-bridge --bison-locations`.
- Raylib se descarga sola con `FetchContent` (tag `5.5`) y se enlaza a los dos binarios.

### Compilar una historia

```bash
src/main/bash/run.sh <archivo>
```

Genera `.build/story.json` y lo sobrescribe en cada ejecución.

### Jugar una historia

```bash
src/main/bash/play.sh [.build/story.json]
```

- El script detecta si no hay pantalla: cuando falta `DISPLAY` y `xvfb-run` está disponible, lo usa automáticamente.
- Las rutas de los recursos en `story.json` son relativas a `.build/`.

![Una decisión en el reproductor, con la opción elegida iluminada](docs/player.png)

| Control | Acción |
|---------|--------|
| Clic, `Espacio` o `Enter` | Completa el texto y pasa al siguiente |
| Mouse, `↑` `↓` y `Enter`, o `1` a `9` | Elige una opción |
| `F5` / `F9` | Guarda / carga la partida (`.build/save.json`) |
| `Esc` | Cierra el reproductor |

---

## Tests

Casi todos son **tests de integración**; no se usa un framework de tests unitarios para C.

```bash
# Correr todos los tests
src/main/bash/test.sh
```

Qué verifican:

- **Casos válidos:** los programas de `src/test/c/accept/` deben compilar y terminar con `0`.
- **Casos inválidos:** los programas de `src/test/c/reject/` deben terminar con un código distinto de cero, por errores sintácticos o semánticos.
- **Generación de JSON:** después de compilar `01-linear-scene`, `.build/story.json` no puede quedar vacío. Si no se puede escribir, el compilador debe terminar con `1`.
- **Guardado:** `SaveLoadTest.c` recorre los caminos de `14-nested-save`, guarda en cada pausa y comprueba que la partida cargada siga igual. No necesita pantalla.
- **Prueba del reproductor:** compila `06-graphics` y abre el reproductor, con `xvfb-run` si no hay pantalla, para comprobar que no falle.

### Correr un solo test

```bash
src/main/bash/run.sh src/test/c/accept/01-linear-scene; echo $?
```

Un `0` al final indica que el programa fue aceptado.

---

## Entorno de desarrollo con Docker

```bash
# Iniciar un contenedor temporal
docker compose run --rm compiler

# Dentro del contenedor, compilar y probar como siempre
src/main/bash/build.sh
src/main/bash/test.sh

# Al terminar, fuera del contenedor
docker compose down
```

- Archivo de Compose: `compose.yaml`
- Dockerfile: `src/main/docker/compiler/Dockerfile` (Ubuntu 24.04, herramientas de compilación y headers de X11 y OpenGL para Raylib)
- Admite un archivo `.env` opcional para `ENVIRONMENT`, `LOG_IGNORED_LEXEMES` y `LOGGING_LEVEL`.

---

## Integración continua

Workflow de GitHub Actions: `.github/workflows/pipeline.yaml`

Se ejecuta en cada `push` y cuando un pull request se cierra o se reabre.

Pasos:

1. Instala las dependencias: `bison cmake flex gcc g++ git make xvfb`
2. Instala los paquetes de X11 y OpenGL que necesita Raylib
3. Da permisos de ejecución a los scripts
4. Corre `build.sh`
5. Corre `test.sh`
6. Prueba el reproductor sin pantalla, en un paso aparte (**Player test**)

---

## Problemas frecuentes

### «Story JSON not found»

Corré `src/main/bash/run.sh <archivo>` antes de `play.sh`. El compilador es el que genera `.build/story.json`.

### «Cannot open asset file», pantalla negra o sin audio

Las rutas de los recursos son **relativas a la carpeta `.build/`**. Si tus archivos están en la raíz del repositorio, anteponé `../`:

```story
asset bg = "../src/test/assets/img/background.png";
```

### Errores de pantalla o audio en Docker, CI o sin pantalla

Raylib necesita una pantalla para funcionar. Si no hay una:

- `play.sh` **detecta** que falta `DISPLAY` y usa `xvfb-run --auto-servernum`.
- Si ejecutás el reproductor directamente, usá: `xvfb-run --auto-servernum ./.build/storyscript-player .build/story.json`
- En contenedores sin placa de sonido puede no haber audio. El reproductor contempla ese caso.

### AddressSanitizer informa fugas al salir

El orden de cierre importa: `Engine_destroy` **debe** ejecutarse antes que `CloseAudioDevice()` y `CloseWindow()`. `PlayerEntryPoint.c` ya lo respeta, así que no cambies el orden de esas llamadas.

### Advertencias «Clock skew detected» al compilar

Se deben a diferencias de hora en el sistema de archivos de Docker o WSL. Se pueden ignorar.

### Agregar un archivo `.c`

Hay que sumarlo a la lista `add_executable` de `CMakeLists.txt`, porque las fuentes nuevas **no** se detectan solas. El compilador y el reproductor tienen bloques separados.

---

## Autores

Mateo Andrioli, Antonio Valentinuzzi y [colaboradores](https://github.com/matsdah/StoryScript/graphs/contributors).

## Licencia

[MIT](LICENSE.md). La tipografía [Alegreya](https://github.com/huertatipografica/Alegreya), de Juan Pablo del Peral, se distribuye con la [SIL Open Font License](src/main/resources/fonts/OFL.txt). Basado en [Flex-Bison-Compiler](https://github.com/Alpha-Theta-Gamma-Mu/Flex-Bison-Compiler), de Agustín Golmar.
