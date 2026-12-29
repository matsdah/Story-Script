# Esquema del JSON de salida

[Volver al README](../README.md)

Cuando la compilación termina bien, `.build/story.json` tiene esta forma:

```json
{
  "meta": {
    "version": "1.0",
    "source": "path/to/input.story"
  },
  "actors": [
    { "id": "aria", "name": "Aria", "color": "#FF5733" }
  ],
  "assets": [
    { "id": "bg_forest", "path": "assets/img/forest.png" }
  ],
  "declarations": [
    { "kind": "set", "identifier": "score", "op": "=", "expression": { ... } }
  ],
  "scenes": [
    {
      "name": "Intro",
      "statements": [
        { "kind": "show", "target": "background", "resourceId": "bg_forest" },
        { "kind": "dialogue", "actorId": "aria", "text": "Hello!" },
        { "kind": "choice", "options": [
          { "text": "Yes", "statements": [ ... ] },
          { "text": "No",  "statements": [ ... ] }
        ]},
        { "kind": "if", "condition": { ... }, "then": [ ... ], "else": [ ... ] },
        { "kind": "goto", "scene": "NextScene" },
        { "kind": "end" }
      ]
    }
  ]
}
```

## Codificación de expresiones

| Tipo | Campos |
|------|--------|
| entero | `{"kind":"integer","value":42}` |
| identificador | `{"kind":"identifier","name":"score"}` |
| binaria | `{"kind":"binary","op":"+","left":{...},"right":{...}}` |

## Codificación de condiciones

| Tipo | Campos |
|------|--------|
| comparación | `{"kind":"comparison","op":">","left":{...},"right":{...}}` |
