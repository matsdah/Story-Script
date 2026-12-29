# Referencia del lenguaje

[Volver al README](../README.md)

## Declaraciones

Todas las declaraciones son globales y deben ir antes de las escenas.

### Personaje

```story
character "Nombre visible" as id color #RRGGBB;
```

Ejemplo:

```story
character "Aria" as aria color #FF5733;
```

### Recurso

```story
asset id = "ruta/al/archivo";
```

Las rutas de los recursos son **relativas a `.build/story.json`**, es decir, a la carpeta `.build/`. Para usar archivos de la raíz del repositorio, anteponé `../`:

```story
asset bg = "../src/test/assets/img/background.png";
asset bgm = "../src/test/assets/audio/music.wav";
```

### Variable global

```story
set id = expresion;
set id += expresion;
set id -= expresion;
```

Ejemplo:

```story
set score = 0;
set score += 10;
set score -= 5;
```

## Escenas

La historia se ejecuta dentro de escenas. La primera que se declara es el punto de entrada, y el reproductor usa su nombre como título de la historia.

```story
scene "NombreDeEscena" {
    // sentencias...
}
```

## Sentencias

Todas las sentencias ejecutables van dentro de un bloque `scene`.

### Diálogo

```story
idPersonaje "Texto a mostrar.";
```

Ejemplo:

```story
aria "Te damos la bienvenida.";
```

### Mostrar y ocultar imágenes

```story
show background assetId;
show sprite assetId;
hide background assetId;
hide sprite assetId;
```

Ejemplo:

```story
show background bg_forest;
show sprite char_hero;
hide sprite char_hero;
```

### Reproducir y detener audio

```story
play music assetId;
play sound assetId;
stop music assetId;
stop sound assetId;
```

Ejemplo:

```story
play music bgm_theme;
play sound sfx_click;
stop sound sfx_click;
stop music bgm_theme;
```

### Decisión

```story
choice {
    "Texto de la opción" {
        // sentencias de esta rama
    }
    "Otra opción" {
        // sentencias de esta rama
    }
}
```

Ejemplo:

```story
choice {
    "Ir por lo seguro" {
        aria "Una sabia elección.";
        goto "Final_Seguro";
    }
    "Entrar a la cueva" {
        aria "Valiente, pero arriesgado.";
        goto "Final_Oscuro";
    }
}
```

### If / Else

```story
if (expresion operador expresion) {
    // si se cumple
} else {
    // si no se cumple (opcional)
}
```

Operadores de comparación: `<`, `<=`, `>`, `>=`, `==`, `!=`.

Ejemplo:

```story
if (score > 5) {
    aria "¡Gran puntaje!";
} else {
    aria "A seguir intentando.";
}
```

### Set (dentro de una escena)

Tiene la misma sintaxis que el `set` global, pero va dentro de una escena:

```story
set lives -= 1;
set total = (points * 2) + bonus;
```

### Goto

Salta a otra escena, sin condiciones:

```story
goto "EscenaDestino";
```

La escena de destino tiene que existir; lo verifica el analizador semántico.

### End

Termina la ejecución:

```story
end;
```

## Expresiones

Las expresiones trabajan solo con enteros y admiten:

- Literales enteros: `42`, `0`. No hay menos unario: para un valor negativo, escribí `0 - 3`.
- Identificadores (variables): `score`, `bonus`
- Paréntesis para agrupar: `(a + b) * 2`
- Operadores aritméticos (`* /` tienen precedencia sobre `+ -`):
  - `+` suma
  - `-` resta
  - `*` multiplicación
  - `/` división

Ejemplo:

```story
set result = (score + bonus) * 2 - 5;
```

## Comentarios

```story
// Comentario de una línea

/*
 * Comentario de varias líneas
 */
```

## Cargar otros archivos (avanzado)

```story
load "otro_archivo.story";
```

El analizador léxico apila el archivo cargado como entrada e incorpora sus declaraciones y escenas en ese punto.
