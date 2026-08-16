/*
  ==============================================================================

    FillPattern.cpp
    Standard MIDI file (format 0) writer for exported fills.

  ==============================================================================
*/

#include "FillPattern.h"

#include <cmath>

namespace dfg
{

namespace
{
    constexpr int kTicksPerQuarter = 960;

    void pushBE32 (std::vector<uint8_t>& out, uint32_t v)
    {
        out.push_back (static_cast<uint8_t> ((v >> 24) & 0xFF));
        out.push_back (static_cast<uint8_t> ((v >> 16) & 0xFF));
        out.push_back (static_cast<uint8_t> ((v >> 8) & 0xFF));
        out.push_back (static_cast<uint8_t> (v & 0xFF));
    }

    void pushBE16 (std::vector<uint8_t>& out, uint16_t v)
    {
        out.push_back (static_cast<uint8_t> ((v >> 8) & 0xFF));
        out.push_back (static_cast<uint8_t> (v & 0xFF));
    }

    /** MIDI variable length quantity. */
    void pushVarLen (std::vector<uint8_t>& out, uint32_t value)
    {
        uint8_t buffer[5];
        int count = 0;

        buffer[count++] = static_cast<uint8_t> (value & 0x7F);
        value >>= 7;

        while (value > 0)
        {
            buffer[count++] = static_cast<uint8_t> ((value & 0x7F) | 0x80);
            value >>= 7;
        }

        while (count > 0)
            out.push_back (buffer[--count]);
    }

    struct MidiEvent
    {
        uint32_t tick;
        uint8_t  status;
        uint8_t  data1;
        uint8_t  data2;
        int      order; // keeps note-offs behind note-ons at the same tick
    };
}

std::vector<uint8_t> renderMidiFile (const FillPattern& pattern, double bpm, bool includeLanding)
{
    const double ticksPerStep = static_cast<double> (kTicksPerQuarter)
                              / static_cast<double> (std::max (1, pattern.getStepsPerBeat()));

    std::vector<MidiEvent> events;
    events.reserve (pattern.getNotes().size() * 2 + 4);

    auto addNoteEvents = [&] (const Note& n, double positionSteps)
    {
        const auto& info = drumInfo (n.drum);
        const double startTicks = positionSteps * ticksPerStep;
        const double endTicks   = startTicks + std::max (0.05f, n.lengthSteps) * ticksPerStep;

        const uint32_t on  = static_cast<uint32_t> (std::max (0.0, startTicks));
        const uint32_t off = static_cast<uint32_t> (std::max (startTicks + 1.0, endTicks));

        events.push_back ({ on,  0x99, static_cast<uint8_t> (info.midiNote),
                            static_cast<uint8_t> (std::clamp (n.velocity, 1, 127)), 1 });
        events.push_back ({ off, 0x89, static_cast<uint8_t> (info.midiNote), 0, 0 });
    };

    for (const auto& n : pattern.getNotes())
        addNoteEvents (n, static_cast<double> (n.position()));

    if (includeLanding && pattern.hasLanding)
        addNoteEvents (pattern.landing, static_cast<double> (pattern.getNumSteps()));

    std::stable_sort (events.begin(), events.end(),
                      [] (const MidiEvent& a, const MidiEvent& b)
                      {
                          if (a.tick != b.tick)
                              return a.tick < b.tick;

                          return a.order > b.order;
                      });

    //==========================================================================
    std::vector<uint8_t> track;

    // Tempo meta event.
    const uint32_t microsPerQuarter = static_cast<uint32_t> (60000000.0 / std::max (20.0, bpm));
    pushVarLen (track, 0);
    track.push_back (0xFF);
    track.push_back (0x51);
    track.push_back (0x03);
    track.push_back (static_cast<uint8_t> ((microsPerQuarter >> 16) & 0xFF));
    track.push_back (static_cast<uint8_t> ((microsPerQuarter >> 8) & 0xFF));
    track.push_back (static_cast<uint8_t> (microsPerQuarter & 0xFF));

    // Track name.
    const std::string trackName = pattern.name.empty() ? std::string ("Drum Fill") : pattern.name;
    pushVarLen (track, 0);
    track.push_back (0xFF);
    track.push_back (0x03);
    pushVarLen (track, static_cast<uint32_t> (trackName.size()));
    track.insert (track.end(), trackName.begin(), trackName.end());

    uint32_t lastTick = 0;

    for (const auto& e : events)
    {
        pushVarLen (track, e.tick - lastTick);
        lastTick = e.tick;
        track.push_back (e.status);
        track.push_back (e.data1);
        track.push_back (e.data2);
    }

    // End of track.
    pushVarLen (track, 0);
    track.push_back (0xFF);
    track.push_back (0x2F);
    track.push_back (0x00);

    //==========================================================================
    std::vector<uint8_t> file;
    file.reserve (track.size() + 22);

    file.push_back ('M'); file.push_back ('T'); file.push_back ('h'); file.push_back ('d');
    pushBE32 (file, 6);
    pushBE16 (file, 0);                                    // format 0
    pushBE16 (file, 1);                                    // one track
    pushBE16 (file, static_cast<uint16_t> (kTicksPerQuarter));

    file.push_back ('M'); file.push_back ('T'); file.push_back ('r'); file.push_back ('k');
    pushBE32 (file, static_cast<uint32_t> (track.size()));
    file.insert (file.end(), track.begin(), track.end());

    return file;
}

//==============================================================================
JsonValue patternToJson (const FillPattern& pattern)
{
    auto v = JsonValue::object();
    v.set ("steps", pattern.getNumSteps());
    v.set ("stepsPerBeat", pattern.getStepsPerBeat());
    v.set ("name", pattern.name);
    v.set ("notesText", pattern.notesText);

    auto array = JsonValue::array();

    for (const auto& n : pattern.getNotes())
    {
        auto note = JsonValue::object();
        note.set ("d", n.drum);
        note.set ("s", n.step);
        note.set ("v", n.velocity);

        // Micro-timing is tiny but meaningful - store it whenever it is not
        // exactly zero, otherwise a saved preset loses its humanisation.
        if (std::fabs (n.offset) > 1.0e-6f) note.set ("o", n.offset);
        if (n.accent)                      note.set ("a", true);
        if (n.userEdited)                  note.set ("u", true);
        if (std::fabs (n.lengthSteps - 0.5f) > 0.001f) note.set ("l", n.lengthSteps);

        array.append (note);
    }

    v.set ("notes", array);

    if (pattern.hasLanding)
    {
        auto landing = JsonValue::object();
        landing.set ("d", pattern.landing.drum);
        landing.set ("v", pattern.landing.velocity);
        v.set ("landing", landing);
    }

    return v;
}

FillPattern patternFromJson (const JsonValue& json)
{
    FillPattern pattern (json["steps"].asInt (32));
    pattern.setStepsPerBeat (json["stepsPerBeat"].asInt (4));
    pattern.name      = json["name"].asString();
    pattern.notesText = json["notesText"].asString();

    const auto& notes = json["notes"];

    for (size_t i = 0; i < notes.size(); ++i)
    {
        const auto& n = notes.at (i);

        Note note;
        note.drum        = n["d"].asInt (0);
        note.step        = n["s"].asInt (0);
        note.velocity    = n["v"].asInt (100);
        note.offset      = n["o"].asFloat (0.0f);
        note.accent      = n["a"].asBool (false);
        note.userEdited  = n["u"].asBool (false);
        note.lengthSteps = n["l"].asFloat (0.5f);
        pattern.addNote (note);
    }

    if (json.has ("landing"))
        pattern.setLanding (json["landing"]["d"].asInt (drumIndex (Drum::Crash)),
                            json["landing"]["v"].asInt (110));

    pattern.sort();
    return pattern;
}

} // namespace dfg
