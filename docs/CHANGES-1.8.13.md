# StarDroid 1.8.13

Corrects two paths missed by the previous Classic multiplayer panel fix:
converted layouts use a different image path, and Android can automatically
scale float-position bitmap draws when bitmap and Canvas densities differ.
Version 1.8.12 only recognized one filename and two pixel resolutions.

The connection panel is now identified by its layout role and drawn explicitly
at the original artwork's 340x234 size. This applies to existing imported data.
HD and Carbot replacements retain their separate authored geometry.

App Options diagnostics now retain the panel's source dimensions, first-draw
densities, graphics mode and chosen rendering path after leaving this screen.

The native engine, saves and wireless protocols are unchanged. This is a
presentation correction with additional diagnostics; it does not change game
rules or networking. Retained animation checks and other menu comparisons pass.

The new host tests reproduce errors in 1.8.12 and pass with this change. They
use original layouts/art plus constructed imported and HD/Carbot variants.
They do not confirm the exact file or rendering behavior on the user's phone.
See VALIDATION.md for the full test scope.
