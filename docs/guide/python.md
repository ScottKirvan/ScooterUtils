# Python Scripting

Call the Scooter Utilities runtime library from Unreal Editor Python scripts.

Every Scooter Utilities Blueprint node is also available in the editor's Python environment through the `unreal` module. You don't need to set anything up beyond enabling Python.

## Enabling Python

1. In the **Main Menu**, go to **Edit** > **Plugins**.

2. Enable **Python Editor Script Plugin**, then restart the editor.

3. Open the Python console: in the **Output Log**, switch the command box from **Cmd** to **Python**.

> [!NOTE]
> Editor Python runs only in the editor, not in packaged games.

## Name Mapping

Unreal converts the C++ names automatically:

* **Classes** drop their `U` prefix: `UBPReflection` becomes `unreal.BPReflection`.
* **Enums** drop their `E` prefix, and their values become upper snake case: `EDebugLevel::Warning` becomes `unreal.DebugLevel.WARNING`.
* **Functions and parameters** become snake case: `GetCallingBlueprintName` becomes `get_calling_blueprint_name`.
* **Output pins** come back as a tuple, after the return value if there is one.

| Blueprint category | Python class |
| ------------------ | ------------ |
| [Global Config](./blueprint-nodes/global-config) | `unreal.ScooterUtilsBPLibrary` |
| [Debug Print](./blueprint-nodes/debug-print) | `unreal.SUDebugPrint` |
| [Blueprint Reflection](./blueprint-nodes/blueprint-reflection) | `unreal.BPReflection` |
| [Lorem Ipsum](./blueprint-nodes/lorem-ipsum) | `unreal.LoremIpsumGenerator` |

`unreal.JSONBlueprintLibrary` and `unreal.FileIO` are now in a separate plugin, with the same names. See [JSON and File IO Moved](./blueprint-nodes/json/).

For what each function does, see the matching Blueprint node page.

> [!TIP]
> Run `help(unreal.ScooterUtilsBPLibrary)` in the Python console to list every function and its exact signature.

## Examples

Write to a log file from a script:

```python
import unreal

unreal.SUDebugPrint.log_message("Scripts.log", unreal.DebugLevel.WARNING, "Batch import finished", "ImportScript")
```

Generate placeholder text:

```python
text = unreal.LoremIpsumGenerator.generate_words(5)
unreal.log(text)
```
