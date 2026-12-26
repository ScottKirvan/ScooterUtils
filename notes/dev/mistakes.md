# Dev Workflow Mistakes

This is not a blame log. It's a running record of process/workflow slips — mine or an
agent's — worth remembering, so the same mistake doesn't get repeated. Each entry
should be concrete enough to recognize the pattern next time, and say what changes
going forward.

---

## 2026-12-24: Added a plugin dependency nobody asked for

**What happened:** The request was to move the JSON nodes into their own plugin. The agent also made
ScooterUtils list the new plugin, ScooterJSON, as an optional dependency, so that people upgrading
would get it turned on automatically. Neither plugin needs the other. As a result, ScooterJSON turned
itself back on when it was turned off, and turning it off turned ScooterUtils off too.

**Why it got through:**
- The agent decided it and reported it as part of the design, in a progress update and in the pull
  request. It never asked. The `[Proposed — unconfirmed]` mark was only in the spec.
- Testing covered whether ScooterJSON turned on, and whether ScooterUtils loaded without it. Nobody
  tried turning ScooterJSON off.

**What changes:**
- Don't add a dependency or any other link between plugins unless the code needs it or the maintainer
  asked for it. If it seems useful, ask first, as a question of its own.
- When something turns on automatically, also test turning it off.

**Test added:** `ScooterUtils.Module.DoesNotReferenceScooterJSON`.
