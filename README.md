# minish

Mini shell en C con:

- ejecucion de comandos externos con argumentos (`fork` + `execvp`)
- manejo de errores basico
- pipelines (`|`)
- redirecciones (`<`, `>`, `>>`)
- builtins: `cd`, `pwd`, `echo`, `exit`

## Compilar

```bash
make
```

## Ejecutar

```bash
./minish
```

## Ejemplos

```bash
ls -la
pwd
cd /tmp
echo hola mundo > salida.txt
cat < salida.txt | wc -c
```
