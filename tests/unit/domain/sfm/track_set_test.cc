#include "domain/sfm/track_set.h"

#include <gtest/gtest.h>

namespace phase::domain::sfm {

static TrackSet TwoTracks() {
  TrackSet tracks;
  tracks.set_image_indices({0, 1, 0, 1, 2});
  tracks.set_feature_indices({4, 5, 6, 7, 8});
  tracks.positions().setZero(5, 2);
  tracks.set_track_offsets({0, 2, 5});
  return tracks;
}

TEST(TrackSetTest, StartsEmptyAndValid) {
  const TrackSet tracks;
  EXPECT_TRUE(tracks.IsValid());
  EXPECT_EQ(tracks.TrackCount(), 0u);
  EXPECT_EQ(tracks.ObservationCount(), 0u);
}

TEST(TrackSetTest, CountsTracksAndObservations) {
  const TrackSet tracks = TwoTracks();
  EXPECT_TRUE(tracks.IsValid());
  EXPECT_EQ(tracks.TrackCount(), 2u);
  EXPECT_EQ(tracks.ObservationCount(), 5u);
  EXPECT_EQ(tracks.feature_indices()[4], 8u);
}

TEST(TrackSetTest, RejectsOffsetsThatDoNotCoverTheObservations) {
  TrackSet tracks = TwoTracks();
  tracks.set_track_offsets({0, 2, 4});
  EXPECT_FALSE(tracks.IsValid());
  tracks.set_track_offsets({0, 3, 2, 5});
  EXPECT_FALSE(tracks.IsValid());
  tracks.set_track_offsets({});
  EXPECT_FALSE(tracks.IsValid());
}

TEST(TrackSetTest, RejectsColumnsOfDifferentLengths) {
  TrackSet tracks = TwoTracks();
  tracks.feature_indices().pop_back();
  EXPECT_FALSE(tracks.IsValid());
  tracks = TwoTracks();
  tracks.positions().setZero(4, 2);
  EXPECT_FALSE(tracks.IsValid());
}

}  // namespace phase::domain::sfm
