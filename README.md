# journal.md

A quiet desktop journal for writing in Markdown. Keep a daily diary, collect field notes or give each trip its own notebook. Everything works offline, with no account required.

Each notebook is a folder on your computer. Every page is a Markdown file you can read in any text editor.

![The Field notes notebook in journal.md, with dated pages beside an entry titled The first rain](docs/journal.png)

## Running on Linux

If you have the AppImage, mark it as executable in your file manager and open it. An installed copy appears in the application launcher as **journal.md**.

For a source checkout, follow the [build and install guide](docs/building.md).

## Your first entry

1. Choose **+ New** in the library. Give your notebook a name and pick a colour.
2. Keep the default location under `Documents/journal.md` or choose **Change…**. The app remembers your choice for future notebooks.
3. Type a title on the **Untitled** page, press **Enter** and start writing.

journal.md saves after a short pause, when you switch pages and when you close the app. The next time you open it, you’ll return to your last notebook.

Right-click a notebook in the library to rename it, change its colour or export a ZIP.

## While you write

**Markdown appears as you type.** Try `## The sound of it` for a heading or `*shhh*` for italics. Move the cursor back to a line to see and edit its Markdown markers.

**Add a photo** by dragging it onto the page, pasting it or choosing **Menu → Insert image…**. Click an image to edit its link. Move to another line to see the image again.

**Press F11** to hide the sidebar and writing controls. Press it again to bring them back. Switch between light and dark themes with **Ctrl+Shift+L**.

## Finding your way back

Remember a phrase? Press **Ctrl+F** to search titles and text in the open notebook, including the current draft. Remember the day? Press **Ctrl+Shift+C** to see which dates have entries.

Right-click a page in the sidebar to rename, duplicate or delete it. If you’re writing about yesterday, choose **Edit date…** to put the page on the right day in the calendar. The original creation time stays intact.

To recover a deleted page, choose **Menu → Restore page…**.

## Moving and backing up your journal

| What you want to do | How |
| --- | --- |
| Move a notebook | Copy its entire folder, then choose **Open…** in the library and select the new location. |
| Back up a notebook | Right-click the notebook title in the library or sidebar, choose **Export notebook ZIP…** and save the archive outside the notebook. |
| Restore a backup | Choose **Import ZIP…** in the library. journal.md checks the archive and creates a separate folder. |
| Bring in a Markdown file | Choose **Menu → Import Markdown…**. Plain files get today’s date and a title from the filename. |
| Export one page | Press **Ctrl+Shift+S** to save the Markdown body. Image links stay in the text, so copy the images separately if needed. |

**Before sharing a backup**, keep in mind that the ZIP is unencrypted and includes the entire notebook, even deleted pages in `.trash/` and unused images.

<details>
<summary>Notebook files and import compatibility</summary>

A notebook contains `notebook.json`, an `entries/` folder for pages and an `attachments/` folder for images. Keeping these together preserves the relative links between pages and photos.

- **Pages** use UTF-8 Markdown. A YAML header holds the page ID, title, creation time and optional journal date. Importing plain Markdown creates this header. A file starting with `---` must have a valid journal.md header.
- **Images** can be PNG, JPEG, GIF, WebP or BMP. A relative link on its own line displays the image if the file is inside the notebook. Missing or external images stay visible as Markdown.
- **ZIP imports** accept one version 1 notebook at the archive root or inside a single enclosing folder. The limits are 10,000 items, 2 GiB uncompressed and 32 MiB per Markdown or configuration file. Encrypted archives and symbolic links are unsupported.

If another editor changes a page on disk, journal.md stops saving and keeps your draft open. Choose **Save as new page** to keep both versions. Reopen the notebook to pick up external changes.

</details>

<details>
<summary>Keyboard shortcuts</summary>

| Shortcut | Action |
| --- | --- |
| Ctrl+N | Create a notebook in the library or a page in the editor |
| Ctrl+O | Open a notebook in the library or import Markdown in the editor |
| Ctrl+S | Save now |
| Ctrl+Shift+S | Export the current page |
| Ctrl+B / Ctrl+I | Toggle bold or italics |
| Ctrl+1 / Ctrl+2 / Ctrl+3 | Toggle a heading level |
| Ctrl+D | Change the page date |
| Ctrl+F | Search the notebook |
| Ctrl+Shift+C | Open the calendar |
| Shift+F10 | Open the menu for a focused notebook or page |
| Ctrl+Shift+L | Switch themes |
| F11 | Toggle focus mode |
| Escape | Close search, leave focus mode or return to the library |

</details>

[MIT License](LICENSE)
