**The problem:** Unreal's MVVM plugin keeps a shared, game-wide storage space for viewmodels, which UI widgets can look up by name. But the plugin only finds viewmodels there. It never creates them. So if a widget loads before someone has put its viewmodel in that storage, the widget gets nothing and its UI silently stays empty. Doing it by hand also means repeating a lot of boilerplate, and the names have to match exactly in several places, so it's easy to break with a typo.

How this code helps: It's a small helper toolkit that:

- Finds or creates a viewmodel in one step. If it already exists, you get it back. If not, it's made and stored automatically, so widgets can always find it.
- Returns the exact type you asked for, so you don't have to convert it yourself, and it catches wrong types at compile time.
- Keeps the names in project settings, in one place, instead of scattering them as text through the code, so a typo is much less likely
