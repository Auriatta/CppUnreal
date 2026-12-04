**Problem:** Unreal engine in version 5 has a very specific way to manage the widgets. Mostly created as an API for adding or removing widgets(UI elements, e.g., equipment menu) to/from the screen. This requires additional code, and each function has many properties that aren't intuitive, which slows down the implementation of new UI elements. Also, to find out if some widget is on screen, you have to write functionality each time, specifically just to check.

**Solution:** A class that will handle widget management in an optimised way. Manager can remove completly the widget (so the loading it again will take time), or can remove it from the rendering screen and calculation process, but still leaving it in the memory, which will reduce loading time. Depands on the developers needs.

Additionally, I have added subwidgets, so each widget can spawn subwidgets like a window to provide a name or confirmation window.

Pre-naming UI elements and linking them with widgets eliminate issue with figure out where I can find specific widget. This also provides the ability to easily summon a reference to the widget object, so it can be easily further manipulated.

First system design draw (without subwidgets):
<img width="986" height="1071" alt="722281064-fe4817cc-048f-4014-af92-17b9f393b270" src="https://github.com/user-attachments/assets/b9019962-278b-4430-8c51-1e2eb7074847" />
