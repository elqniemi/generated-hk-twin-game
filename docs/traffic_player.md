# Traffic around the McLaren

A driver approaching the McLaren brakes, follows at low speed and waits when it parks. A second driver can join the queue even when the cars use different circuits along the same street. When the lane clears, they accelerate in order. A car waiting for a green light can remain stopped after the McLaren leaves.

Drivers wait in their surveyed lane. They do not attempt overtaking manoeuvres. A player reversing into a queue or cutting across a bonnet at close range can still make contact. Driving resolves those impacts.

The [surface transit driver](surface_transit.md#driving) publishes the dimensions of the selected bus, tram or Light Rail vehicle. When you start a bus shift or take over steering, an ambient car can already be waiting in the same space. The game replays its approach from a recent clear time so it can stop behind the bus.

## Game integration

Include `traffic.hpp`. After a successful call, recovery or park, and after each driving tick, publish the pose with the same absolute time used to draw the street. Continue publishing while parked, including after a jump in the city clock. Clear the response when the car leaves the world.

```cpp
if(drive.active||drive.parked)
 roadflow::player(r.time,drive.p,forward(drive.yaw),drive.streets.loops);
else roadflow::clearPlayer();
```

Only publication advances a queue. The renderer, collision map, mirrors and street audio keep calling `roadflow::vehicles(loop, clock, visit)`. A query ahead of the published time predicts traffic on a copy, holding the last known player pose fixed. This lets the launch search sample two seconds ahead without moving the live traffic. Earlier queries use the seeded timetable. A rewind published at the same parked location checks for a newly coincident vehicle and replays its approach from a recent clear time.

## Motion and cost

- With no player, the original seed, signal plan, follower spacing, vehicle IDs and wheel travel are unchanged.
- Near the player, each body size is tested against the McLaren on the circuit's actual bends. The heading uses the same points 2.6 metres ahead and behind as the renderer. The height check keeps an elevated car from blocking a street underneath.
- The controller uses braking distance, a reaction allowance and a stationary gap. It limits forward travel at the obstruction, follows the car ahead and checks live signal phases and double stop lines when delayed. A driver can recover up to 1.4 metres per second above cruise toward its scheduled position.
- Affected circuits retain their own points so a district reload cannot invalidate an active queue. A released circuit returns to its timetable when the vehicles catch up or the entire path is beyond 160 metres from the player. Street rendering draws vehicles within 108 metres.
- At Ultra quality the nearby cars have a segmented high brake light at the parcel shelf or spoiler. Minibuses and double deckers carry a pair beside the rear route display. These reuse the existing braking flag and add no point lights.
- No new map data, threads or network requests are required.

## Verification

Run the native checks from the repository root. The short check exercises the two circuits at Po Lam and slow driving at Nam Cheong. It compares rendered poses against collision obstacles, interleaves out-of-order forecasts, parks through a time change, re-enters the car and drives away. It also checks a clear adjacent lane, a separate road deck, a sideways obstruction spanning the circuit join, tile eviction and the Ultra brake lamps. The extended check adds 90 seconds of obstruction and 130 seconds of recovery at clear approaches for seeds 852, 4 and 232613.

```sh
cmake --build build --target harbour_traffic harbour_traffic_player harbour_driving --parallel 2
ctest --test-dir build -R '^(traffic|traffic_player|driving)$' --output-on-failure
build/harbour_traffic_player --all
```

For a street check, use seed 852 at Po Lam station (POA). With driving unlocked, call the McLaren at city time 2 and park. By time 25 a blue saloon, a minibus and taxis should be waiting. Get back in and pull away to see the saloon go first.
