// SPDX-License-Identifier: GPL-3.0-or-later
// Copyright (C) 2026 Lightswitch contributors
#ifndef AUDIOREADS_HPP_
#define AUDIOREADS_HPP_

namespace audio {

/**
 * When the devices may be read anew, which replaces every device and takes a while. Not in the middle of
 * something that goes through them: Windows brings a message from another program (lsw) in during any call that
 * waits. And not while another program waits for the answer to its message. A read that isn't made then is owed,
 * and made from the message loop. Pure, for the unit tests; the audio service's own thread only.
 */
class Reads
{
public:
    /// Something goes through the devices for as long as this lives
    class Scope
    {
    public:
        explicit Scope(Reads& r) : reads(r) { reads.depth++; }
        ~Scope() { reads.depth--; }
        Scope(const Scope&) = delete;
        Scope& operator=(const Scope&) = delete;

    private:
        Reads& reads;
    };

    /// Whether to read now; false: it is owed. `awaited`: another program waits for this one meanwhile
    bool May(bool awaited)
    {
        owed = depth > 0 || awaited;
        return !owed;
    }
    bool Owed() const { return owed; }

private:
    int depth = 0;
    bool owed = false;
};

} // namespace audio

#endif // AUDIOREADS_HPP_
