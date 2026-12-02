# UART protocol

The voice board sends text commands to the vision board. Vision replies to observation requests and forwards commands to the motion controller. Messages end with a newline and use 115200 baud.

## Visual query

The `robot.look_around` MCP tool sends:

```text
QUERY_VISION
```

Vision returns labels from the current frame:

```text
VISION_RESULT:cup, Master:person_1, Hand gesture:five
```

An empty observation returns `VISION_RESULT:nothing`. Known-face labels use the `Master:` prefix; gesture labels use `Hand gesture:`. The voice tool waits up to two seconds for a response. Vision also forwards the query command to the motion controller to trigger its observation movement.

## Body actions

`robot.express_body_language` accepts `action_name` and `repeat_times` from 1 to 3.

| Tool action | UART command | Motion handler |
| --- | --- | --- |
| `hello` | `HELLO` | Action group 14 |
| `acting_cute` | `ACTING_CUTE` | `acting_cute()` |
| `dance` | `DANCE` | `acting_cute()` |
| `attack` | `ATTACK` | Action group 7 and combat lighting |
| `defence` | `DEFENCE` | Action group 16 |
| `stand` | `STAND` | `wake_up()` |
| `respect` | `RESPECT` | Action group 17 |

The `wake_up()` routine changes the body's attitude and then starts a forward walking sequence. The motion controller also accepts `WAKE_UP` for the same routine and `TWIST` for a circular roll/pitch sequence.

## State and emotion messages

The voice board sends `STATE:<state>` during conversation state changes and `EMOTION:<emotion>` when the display emotion changes. The motion loop maps `STATE:LISTENING` to scan lighting, `EMOTION:neutral` to standby lighting, `EMOTION:angry` to combat lighting, and `happy`, `kissy`, `winking` or `laughing` emotions to rainbow lighting.

Xbox input has priority in the motion loop. When the controller has no active input, the loop reads the UART command channel.

