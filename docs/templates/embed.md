# embed

`npp new MyHost --template embed` создаёт минимальный C++-хост и скрипт `script.npp`.

Хост регистрирует нативную функцию `log`, задаёт бюджет инструкций, загружает N++-исходник и вызывает `score`.

Сборка после `cmake --install` N++:

```
cmake -S MyHost -B MyHost/build
cmake --build MyHost/build
./MyHost/build/embed_example
```

Подробности API — в [docs/embedding.md](../embedding.md).
