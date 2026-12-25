# JSON and File IO Moved

The JSON and File IO nodes are now in a separate plugin, Scooter JSON.

Get it from [ScottKirvan/UE_ScooterJSON](https://github.com/ScottKirvan/UE_ScooterJSON), which also has the documentation for these nodes. Blueprints that already use them keep working once it's enabled.

## Updating Blueprints

1. Install Scooter JSON alongside this version of Scooter Utilities.

2. In the **Main Menu**, go to **Edit** > **Plugins**, make sure **Scooter JSON** is enabled, then restart the editor if prompted.

3. Open your project. The nodes load with their connections intact, and no other changes are needed.

> [!WARNING]
> Enable Scooter JSON before you save any Blueprint that uses these nodes. Without it they don't compile, and saving permanently turns variables of the JSON and File IO enum types into plain bytes.

## Updating C++ Code

Add `ScooterJSON` to the dependencies in your module's `.Build.cs` file. The headers, `JSONBlueprintLibrary.h` and `FileIO.h`, and the class and function names are the same.

```csharp
PrivateDependencyModuleNames.AddRange(new string[] { "ScooterUtilsBPLibraryModule", "ScooterJSON" });
```
