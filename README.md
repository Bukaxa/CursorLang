# Cursor Language Indicator

Небольшое приложение для Windows: показывает текущую раскладку клавиатуры (например, RU/EN) рядом с курсором мыши.

## Требования
- Windows 10 или Windows 11
- .NET 8 SDK (для сборки)

## Запуск из исходников
1. Установите .NET 8 SDK.
2. Откройте PowerShell в папке проекта.
3. Выполните:

   ```powershell
   dotnet run
   ```

## Сборка EXE
В PowerShell из папки проекта:

```powershell
dotnet publish -c Release -r win-x64 --self-contained true /p:PublishSingleFile=true
```

Готовый EXE будет находиться в:
`bin\Release\net8.0-windows\win-x64\publish\CursorLanguageIndicator.exe`

## Настройка положения
В `Program.cs` измените константы:
- `CursorOffsetX` — сдвиг вправо от курсора.
- `CursorOffsetY` — вертикальное положение центра плашки относительно нижней части курсора.
- `BadgeWidth` и `BadgeHeight` — размер плашки.

Приложение опрашивает раскладку активного окна примерно каждые 40 мс. Окно индикатора не активируется и не должно перехватывать клики мыши.

## Автоматическая сборка EXE через GitHub

В проект добавлен workflow `.github/workflows/build-windows.yml`.
Загрузите папку проекта в новый GitHub-репозиторий, затем откройте вкладку **Actions** и запустите **Build Windows EXE** через **Run workflow**. После завершения скачайте artifact `CursorLanguageIndicator-win-x64` — внутри будет EXE.
