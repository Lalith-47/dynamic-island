// Marks the Dynamic Island overlay as excluded from screen capture, so it
// never shows up in screenshots or screen recordings (and cannot be picked
// as a capture source). Re-applies if the island restarts.
function markExcluded(window) {
    if (!window) {
        return;
    }
    if (window.resourceClass === "dynamic-island" && !window.excludeFromCapture) {
        window.excludeFromCapture = true;
    }
}

const existing = workspace.windowList();
for (let i = 0; i < existing.length; i++) {
    markExcluded(existing[i]);
}

workspace.windowAdded.connect(markExcluded);
