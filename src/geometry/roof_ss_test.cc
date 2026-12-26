#include <catch2/catch_all.hpp>

#if defined(ENABLE_EXPERIMENTAL) && defined(ENABLE_CGAL)

#include "core/RoofNode.h"
#include "geometry/Polygon2d.h"
#include "geometry/roof_ss.h"

TEST_CASE("straight_skeleton_roof computes a roof for a simple square", "[roof]")
{
  Outline2d outer;
  outer.vertices = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
  const Polygon2d poly(outer);

  const auto roof = roof_ss::straight_skeleton_roof(poly);
  REQUIRE(roof != nullptr);
  REQUIRE(!roof->isEmpty());
}

TEST_CASE("straight_skeleton_roof throws instead of crashing on touching holes (#4362)", "[roof]")
{
  Polygon2d poly;

  Outline2d outer;
  outer.vertices = {{0, 0}, {10, 0}, {10, 10}, {0, 10}};
  outer.positive = true;
  poly.addOutline(outer);

  // Two square holes sharing the corner (5, 5). CGAL::create_interior_straight_skeleton_2()
  // returns a null pointer for this configuration.
  Outline2d hole1;
  hole1.vertices = {{2, 2}, {2, 5}, {5, 5}, {5, 2}};
  hole1.positive = false;
  poly.addOutline(hole1);

  Outline2d hole2;
  hole2.vertices = {{5, 5}, {5, 8}, {8, 8}, {8, 5}};
  hole2.positive = false;
  poly.addOutline(hole2);

  REQUIRE_THROWS_AS(roof_ss::straight_skeleton_roof(poly), RoofNode::roof_exception);
}

TEST_CASE("straight_skeleton_roof throws instead of crashing on pinched boundary (#4362)", "[roof]")
{
  // Two quadrants meeting at a single corner (5, 5), matching the topology produced by
  // difference() { square(10); square(5); translate([5, 5]) square(5); }.
  Outline2d pinched;
  pinched.vertices = {{5, 0}, {10, 0}, {10, 5}, {5, 5}, {5, 10}, {0, 10}, {0, 5}, {5, 5}};
  pinched.positive = true;
  const Polygon2d poly(pinched);

  REQUIRE_THROWS_AS(roof_ss::straight_skeleton_roof(poly), RoofNode::roof_exception);
}

#endif  // defined(ENABLE_EXPERIMENTAL) && defined(ENABLE_CGAL)
