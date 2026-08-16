/*
  ==============================================================================

    FillHistory.h
    Undo/redo stack for fill attempts (20 deep, as specified).

    A history entry stores the pattern *and* the settings that produced it, so
    undoing a fill also puts the panel back the way it was.

  ==============================================================================
*/

#pragma once

#include "FillPattern.h"
#include "FillSettings.h"

#include <vector>

namespace dfg
{

struct HistoryEntry
{
    FillPattern  pattern;
    FillSettings settings;
};

class FillHistory
{
public:
    static constexpr int kMaxDepth = 20;

    /** Records a new fill. Anything that was undone past this point is dropped,
        which is the behaviour people expect from an undo stack.
    */
    void push (const FillPattern& pattern, const FillSettings& settings)
    {
        if (cursor >= 0 && cursor + 1 < static_cast<int> (entries.size()))
            entries.erase (entries.begin() + cursor + 1, entries.end());

        entries.push_back (HistoryEntry { pattern, settings });

        if (static_cast<int> (entries.size()) > kMaxDepth)
            entries.erase (entries.begin());

        cursor = static_cast<int> (entries.size()) - 1;
    }

    bool canUndo() const noexcept { return cursor > 0; }
    bool canRedo() const noexcept { return cursor >= 0 && cursor + 1 < static_cast<int> (entries.size()); }

    bool undo (HistoryEntry& out)
    {
        if (! canUndo())
            return false;

        --cursor;
        out = entries[static_cast<size_t> (cursor)];
        return true;
    }

    bool redo (HistoryEntry& out)
    {
        if (! canRedo())
            return false;

        ++cursor;
        out = entries[static_cast<size_t> (cursor)];
        return true;
    }

    /** Replaces the entry at the cursor - used when the user hand-edits the
        current fill and we do not want a history step per dragged cell.
    */
    void replaceCurrent (const FillPattern& pattern, const FillSettings& settings)
    {
        if (cursor < 0 || entries.empty())
        {
            push (pattern, settings);
            return;
        }

        entries[static_cast<size_t> (cursor)] = HistoryEntry { pattern, settings };
    }

    void clear()
    {
        entries.clear();
        cursor = -1;
    }

    int  size()     const noexcept { return static_cast<int> (entries.size()); }
    int  position() const noexcept { return cursor; }
    bool isEmpty()  const noexcept { return entries.empty(); }

private:
    std::vector<HistoryEntry> entries;
    int cursor = -1;
};

} // namespace dfg
