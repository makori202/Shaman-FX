#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

// Drags a file out of the plug-in window into the host (Ableton), the same way Windows Explorer does.
//
// Why not juce::DragAndDropContainer::performExternalDragDropOfFiles on Windows: since JUCE 6.1 it runs
// the Windows drag loop on a background thread. Inside a plug-in window the mouse belongs to the host's
// UI thread, so in some hosts the drag never "takes" and nothing lands. Here the drag runs on the message
// thread, synchronously, with the Windows shell's own data object for the file (exactly what Explorer
// hands to Ableton when you drag a file from a folder).
// Other platforms use JUCE's implementation.
namespace shamanape
{
    bool dragFileToHost (const juce::File& file, juce::Component* source);
}
