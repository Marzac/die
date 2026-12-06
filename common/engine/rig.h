/**
    DIE ENGINE
    Depth Integration Engine / A modern ray-caster
    (c) Fred's Lab 2024-2026
    Frédéric Meslin / info@fredslab.net
    SPDX-License-Identifier: MIT
    If used commercially, contributions, donations are highly appreciated.

    rig model
*/

#ifndef RIG_H
#define RIG_H

#include "rigobjects.h"

#include <QList>
#include <QString>
#include <QImage>

#include <stdint.h>

static constexpr int RIG_NAME_MAX = 31; ///< characters, without the terminator

/*****************************************************************************/
/**
    \brief A single pose: the joint positions for one frame

    Bones are not stored here; the skeleton topology lives on the Rig and is
    shared by every frame (bones reference joints by index).
*/
struct Frame {
    QList<Joint> joints; ///< indexed by the bones
};

/**
    \brief A named, ordered set of frames
*/
struct Animation {
    char name[RIG_NAME_MAX + 1];
    QList<Frame> frames; ///< played in order, looping
};

/*****************************************************************************/
/**
    \brief Animated sprite skeleton: bones, animations of joint poses, texture strip
*/
class Rig
{
public:
    /// \brief Empty rig, see init()
    Rig();

    /// \brief Empty the rig: no bones, animations, path or textures
    void init();
    /// \brief Release the bones and the animations
    void terminate();

    /// \brief Advance the play cursor by one frame while playing (looping), then refresh currentFrame
    void update();

    /// \brief Save the rig to a file, false when it cannot be opened
    bool save(const QString & filename);
    /// \brief Load a rig file, replacing the current rig, false when it cannot be opened
    bool load(const QString & filename);

// Animations, by index; the ids returned are RIG_UNSELECTED on failure
    int  animationAdd(const char * name); ///< append one with an empty frame, and select it
    void animationDelete(int aId);
    void animationSelect(int aId); ///< and rewind to its first frame

// Frames, within the current animation
    int  frameAdd();            ///< append a copy of the current frame
    int  frameInsert(int at);   ///< insert a copy of the current frame at index
    void frameDelete(int fId);
    void frameSelect(int fId); ///< and move the play cursor there

// Playback
    void play(); ///< from the current frame, if the animation has any
    void stop(); ///< stays on the current frame

// Convenience access to the current animation / frame, nullptr when none
    Animation * currentAnimationPtr();
    Frame     * currentFramePtr();

    QString path; ///< file last loaded
    QImage  textures; ///< texture strip, the bone images index it

    QList<Bone> bones;          ///< skeleton topology, shared by every frame
    QList<Animation> animations;

    int   currentAnimation; ///< index, RIG_UNSELECTED if none
    int   currentFrame; ///< index in the current animation, RIG_UNSELECTED if none
    float playCursor; ///< frame position while playing
    bool  playing;

private:
    /// \brief Remove the animations, nothing selected, stopped
    void clearAnimations();
};

#endif // RIG_H
