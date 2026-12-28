# journal.md

A minimal, local-first desktop journaling application centred around portable notebooks, Markdown and personal writing.

## Philosophy

- User data belongs to the user.
- Prioritise simplicity, privacy and portability.
- The application should feel like a notebook, not a productivity dashboard.
- Avoid unnecessary features and abstractions.

## Technical stack

- Qt 6.5 or later with Qt Quick and QML
- C++20
- CMake 3.21 or later

## Development guidelines

- Use 2-space indentation in QML and 4-space indentation in C++ and CMake.
- Keep the interface in `qml/` and C++ code in `src/`.
- Separate application logic from filesystem operations.
- Prefer small, focused components.
- Avoid unnecessary dependencies.
- Prefer typed QML properties and signals at the C++ boundary.
- Do not silently ignore errors.
- Do not introduce a database without discussing the requirement.
- Preserve existing user files and unknown metadata.
- Never overwrite user data on failed parsing or saving.

## Design guidelines

- Minimal, typography-first interface.
- Use shared QML properties for recurring spacing and colour values.
- Avoid excessive rounded corners, shadows, gradients and decorative elements.
- Support keyboard navigation.
- Prioritise the writing experience.

## Workflow

- Work on one requested phase at a time.
- Explain significant architectural decisions before implementing them.
- Do not implement unrelated features.
- Run relevant checks after changes.
- Summarise changes, limitations and outstanding issues.
