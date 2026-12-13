# Macchina, Wan Chai

Choose **P → Macchina** or run `./play --place macchina`. Walk through the glazed entrance on Gloucester Road. You can turn around and walk back to the same street without changing scenes. **X** near an available stool, lounge seat or dining chair sits down. Press **X** again to return to the same point in the aisle. **F** gives a free camera for the cockpit, counter and other close details.

```sh
./play --place macchina --enter
./play --place macchina --enter --yaw -1.482 --pitch -.259 --fov 55
./play --place macchina --enter --camcorder
```

## Site and scale

The [café](https://automotiveexperience.com/experiences/cafe-macchina) occupies Shop 4, G/F, Centre Point (中怡大廈), 181–185 Gloucester Road. The building matches the Lands Department polygon with ID 1103127069. The north edge sets the angle of the street window and the opening. The rest of the block keeps its generic indoor generator. The café is approximately 15.3 × 10.2 m with a 3.45 m ceiling. The dimensions and positions inside are estimates from the four supplied reference photos. No measured shop plan was available. No photos or personal likenesses are embedded in the game.

## Model and light

The [display car and helmet](macchina-car.md), [coffee bar](macchina-bar.md), [lounge and tables](macchina-seating.md), perforated panels, light boxes, glazing and cases are modelled in metres. The room mesh is built when the player approaches. The display is stationary. Racing marks on it refer to the exhibit visible in the supplied photos. This is an independent reconstruction.

The gallery rasterises nine overhead depth views for contact shadows from broad ceiling panels. Furniture and metal use a local reflection probe projected onto the walls of the room. Glazing also draws the game world outside. The probe approximates reflections of the static room. Changing perspective, moving people, the actual street and the exposed geometry remain live. A separate pair of 40-pose animation tracks moves the staff and the milk pitcher over the cup. Run `python tools/citizens.py --baristas` in the [citizen asset environment](citizens.md) to rebuild just these tracks.

## Checks

```sh
cmake --build build --target harbour_macchina harbour_macchina_bar harbour_macchina_car harbour_macchina_seating
ctest --test-dir build -R '^macchina' --output-on-failure
```

The room test walks through the actual entrance and back outside on four seeds. It checks clearance, connected floor space and transitions at all 19 unoccupied seats. Separate tests check the shape, scale, material and geometry budgets of the exhibit, seating and bar.
