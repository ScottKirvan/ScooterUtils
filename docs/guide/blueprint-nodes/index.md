# Scooter Utilities Blueprint Nodes

An overview of the Blueprint nodes included with Scooter Utilities.

Scooter Utilities includes a runtime Blueprint library with practical helpers grouped by purpose. Unlike the editor tools, most of these nodes work in packaged games as well as in the editor. [Global Config](./global-config) is for editor use only. You can also call the nodes from your own code; see the [C++ Reference](../cpp/).

## Node Categories

All nodes live under the **Scooter Utilities** category in the Blueprint node browser.

| Category | Description |
| -------- | ----------- |
| [Global Config](./global-config) | Read and write values in project config or the current user's editor settings. |
| [Debug Print](./debug-print) | Write timestamped messages to the **Output Log** and, optionally, a log file. |
| [Blueprint Reflection](./blueprint-reflection) | Find out which Blueprint a call came from, along with its content paths. |
| [Lorem Ipsum](./lorem-ipsum) | Generate placeholder text for UI mockups and layout testing. |

> [!NOTE]
> The JSON and File IO nodes are now in a separate plugin. See [JSON and File IO Moved](./json/).

## Finding Nodes

1. Open any Blueprint and **Right-click** on the graph to open the node browser.

2. Type **Scooter Utilities** to list every node, or search with keywords like **config**, **log**, **reflection**, or **lorem**.

Each node has a tooltip that describes its parameters and behavior. Hover over a node or one of its pins to see it.

## Editor-Only Behavior and Packaging

The [Global Config](./global-config) nodes read and write editor settings files, which packaged games don't have.

Some nodes, like [Get Calling Blueprint Path](./blueprint-reflection#get-calling-blueprint-path) and [Get Calling Blueprint Info](./blueprint-reflection#get-calling-blueprint-info), return the most detailed information in editor builds. In packaged builds they fall back to class-level information. See each node's page for details.

> [!TIP]
> Need an example? If you'd like code snippets or Blueprint graphs for any of these nodes, [open an issue](https://github.com/ScottKirvan/ScooterUtils/issues/new?labels=enhancement&title=%5BFEATURE+REQUEST%5D) and ask.
