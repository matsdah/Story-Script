/*
 * El farol del bosque
 *
 * Una historia corta con tres finales que usa todas las construcciones
 * del lenguaje.
 *
 *   Compilar:  src/main/bash/run.sh examples/demo.story
 *   Jugar:     src/main/bash/play.sh
 */

load "examples/elenco.story";

set aceite = 2;      // Lo que queda en el farol de Aria.
set aceite += 1;     // La medida que le regaló Don Elías.
set confianza = 0;   // Cuánto confían en ella los que viven a oscuras.

// La primera escena es el punto de entrada, y su nombre es el título.
scene "El farol del bosque" {
    show background bg_bosque;
    play music bgm_noche;
    narr "Esta noche, por primera vez en cien años, el farol de la plaza no encendió.";
    show sprite spr_aria;
    aria "Don Elías dice que la llama se cansó. Yo digo que alguien se la llevó.";
    aria "Tengo tres medidas de aceite y un bosque entero por delante. He salido con menos.";
    goto "El guardián";
}

scene "El guardián" {
    hide sprite spr_aria;
    narr "A mitad del sendero, una loma abre los ojos.";
    play sound sfx_campana;
    show sprite spr_musgo;
    musgo "Bajá un poco esa luz, farolera. Acá hay quien duerme.";
    musgo "Buscás la primera llama. Está en la cueva, detrás de las raíces, y no está sola. ¿Cómo pensás cruzar mi bosque?";
    choice {
        "Bajar la luz y caminar despacio" {
            set confianza += 2;
            musgo "Así se camina de noche. Voy a pedirles a los hongos que te esperen.";
        }
        "Subir la luz para ver mejor" {
            set aceite -= 2;
            musgo "Vas a ver más, es cierto. También te van a ver a vos.";
        }
        "Convidarles aceite a las luciérnagas" {
            set aceite -= 1;
            set confianza += 1;
            narr "Toman una gota cada una. El claro se enciende de a puntitos.";
            musgo "Hacía mucho que nadie les convidaba nada.";
        }
    }
    goto "La encrucijada";
}

scene "La encrucijada" {
    hide sprite spr_musgo;
    narr "Más adelante el sendero se parte en dos: un puente de raíces y un arroyo que se oye pero no se ve.";
    if (confianza >= 2) {
        narr "Del lado del puente brilla una hilera de hongos. Musgo cumplió.";
    } else {
        set aceite -= 1;
        narr "Nada indica el camino. El aceite baja mientras Aria duda.";
    }
    show sprite spr_aria;
    aria "Bueno. Por algún lado hay que ir.";
    choice {
        "Cruzar por el puente de raíces" {
            aria "Aguantá, puente. Peso poco y vuelvo pronto.";
        }
        "Seguir el ruido del agua" {
            set aceite = aceite / 2;
            narr "El arroyo le llega a la cintura. La mitad del aceite se va con la corriente.";
        }
    }
    goto "La cueva";
}

scene "La cueva" {
    hide sprite spr_aria;
    show background bg_cueva;
    narr "Adentro hace calor. Sobre una piedra arde la primera llama, chiquita y derecha.";
    play sound sfx_campana;
    show sprite spr_umbra;
    umbra "Otra que viene a llevársela.";
    umbra "Cada farol que prenden me corre de un lugar. De la plaza, de los patios, de abajo de las camas.";
    umbra "Esta llama es lo único que me dejó quedarme cerca.";
    goto "La sombra";
}

scene "La sombra" {
    aria "No sabía que alguien vivía en lo oscuro.";
    choice {
        "Sentarse al lado de la llama" {
            set confianza += 2;
            narr "Aria apoya el farol en el piso y se sienta. Por un rato largo nadie dice nada.";
            umbra "Nadie se había quedado antes.";
        }
        "Ofrecerle un trato" {
            set confianza += 1;
            aria "Una llama no se gasta por prender otra. Dejame encender mi farol y te quedás con la tuya.";
            umbra "Eso dicen todos los que tienen farol.";
        }
        "Exigirle que la devuelva" {
            set confianza -= 1;
            aria "Esa llama es del pueblo. Devolvela.";
            umbra "Exigir. Qué palabra tan iluminada.";
        }
    }
    // La confianza vale el doble que el aceite.
    set luz = (confianza * 2) + aceite;
    if (luz >= 6) { goto "Dos llamas"; }
    if (luz > 1)  { goto "Una llama prestada"; }
    goto "A oscuras";
}

scene "Dos llamas" {
    umbra "Llevate una. Dejame una.";
    play sound sfx_campana;
    narr "La primera llama se parte en dos y ninguna queda más chica.";
    hide sprite spr_umbra;
    show background bg_amanecer;
    narr "Al amanecer, el farol de la plaza está encendido. Abajo, alguien dejó un rincón sin luz, con una silla.";
    show sprite spr_aria;
    aria "Es por si quiere venir.";
    stop sound sfx_campana;
    stop music bgm_noche;
    end;
}

scene "Una llama prestada" {
    umbra "Prendé tu farol y andate. La llama se queda conmigo.";
    show background bg_amanecer;
    show sprite spr_aria;
    aria "Alcanza para la plaza. Por ahora alcanza.";
    show sprite spr_musgo;
    musgo "Lo prestado se devuelve, farolera. Ya conocés el camino.";
    stop music bgm_noche;
    end;
}

scene "A oscuras" {
    stop music bgm_noche;
    narr "Umbra cierra la mano. La llama se apaga como se cierra un ojo.";
    hide sprite spr_umbra;
    hide background bg_cueva;
    narr "El farol de Aria dura tres pasos más.";
    show sprite spr_musgo;
    musgo "Dame la mano. De acá se sale despacio.";
    narr "Mañana va a volver. Esta vez, sin levantar la voz.";
    end;
}
