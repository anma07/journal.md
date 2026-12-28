# journal.md

A minimal, local-first desktop journaling application centred around portable notebooks, Markdown and personal writing.

## Philosophy

- User data belongs to the user.
- Prioritise simplicity, privacy and portability.
- The application should feel like a notebook, not a productivity dashboard.
- Avoid unnecessary features and abstractions.

## Technical stack

- Tauri 2
- Svelte 5 and TypeScript
- Vite
- Plain CSS with shared design tokens
- Tiptap for rich Markdown editing
- Rust for native functionality where required

## Development guidelines

- Use 2-space indentation for frontend code.
- Keep UI, application logic and filesystem operations separate.
- Prefer small, focused components.
- Avoid unnecessary dependencies.
- Use strict TypeScript types.
- Do not silently ignore errors.
- Do not introduce a database without discussing the requirement.
- Preserve existing user files and unknown metadata.
- Never overwrite user data on failed parsing or saving.

## Design guidelines

- Minimal, typography-first interface.
- Consistent spacing and colours through CSS variables.
- Avoid excessive rounded corners, shadows, gradients and decorative elements.
- Support keyboard navigation.
- Prioritise the writing experience.

## Workflow

- Work on one requested phase at a time.
- Explain significant architectural decisions before implementing them.
- Do not implement unrelated features.
- Run relevant checks after changes.
- Summarise changes, limitations and outstanding issues.