---
name: munin-application-development
description: Use when designing, implementing, refactoring or reviewing C++ terminal applications built with Munin. Covers composing pages, extending controls, dispatching input, observing application state and coordinating layout and repainting in consuming projects.
---

# Build an application with Munin

Start with the user interaction. Trace one input to an application request and one application update back to the affected controls. Include updates that arrive without input. Identify which object owns each value and how long each subscription lives.

Check the Munin version the application actually builds against. Read the relevant public headers and a nearby application example before choosing factories, signals or overrides. Older applications may implement controls now supplied by Munin. Keep application changes within the public API and follow the consuming project's conventions.

## Compose the page

Sketch the component tree, including who receives spare space, what scrolls, and what remains visible on a small terminal. Choose the simplest technique that satisfies the behaviour.

1. Configure a standard control. Check `make_edit`, `make_list`, `make_button` and `make_text_area` before implementing equivalents.
2. Compose controls with `munin::view`, layouts and decorators. Look for `rows`, `centred`, `padded` and `spacer` for forms. Let frames own decoration and scroll panes own viewport behaviour.
3. Wrap a control in a composite to add behaviour or present a small semantic interface. Keep child controls private where possible.
4. Override only the missing behaviour on a suitable extensible component. Preserve inherited contracts for focus, size, dispatch and drawing.
5. Draw a custom component when the content has its own spatial rules, such as a tactical map. Confine coordinate arithmetic and glyph generation to that component. Keep adjacent menus, logs and forms in the surrounding layout.

For a chat page, put a framed roster in the north of a compass layout, a scrolling transcript in the centre and a command prompt in the south. The transcript absorbs spare height. A roster that needs width-dependent pagination can change its own rendering without changing the page.

When reviewing a screen assembled from strings, look for regions that need independent focus, sizing, scrolling or input. Extract those regions first. Keep a simple static label simple. Flag recurring gaps in the public API separately from the application change.

## Translate input into intent

Connect existing signals before intercepting raw keys. Handle each gesture at the lowest level that understands it. A prompt can use an edit's acceptance signal for submission and intercept Up and Down for history. Forward unhandled events once through the composite base, retaining the original `event_context` where supplied. Leave editing, focus traversal, mouse capture and click synthesis to Munin.

Expose a semantic event such as `on_command(text)` or `on_character_selected(id)`. Let the page or shell translate that into an application request. Keep domain decisions with the application. If a request can fail, represent pending input separately and apply the actual outcome when it arrives.

## Connect views to their data

Use a direct setter for a simple local update. When multiple views consume the same data, changes arrive independently, or intermediate pages merely forward setters, expose current state and change notifications from an application-owned presentation model. Use the project's existing mechanisms. A local model is sufficient.

| State | Owner | On update |
| --- | --- | --- |
| Occupants, messages, available targets | Application or its presentation model | Apply the supplied facts in order |
| Focus, draft text, selection, scroll position | View or interaction controller | Preserve valid choices and reconcile invalid ones |
| Formatted labels, visible tiles, action hints | View or adapter | Derive from current facts, interaction and allocated size |

For a roster, connect the view to the occupants source and immediately populate it from the current value on the same serial UI context. Convert occupants to display names at the binding. A page opened after a join then shows the correct roster without asking the shell to replay events. Preserve selection by stable identity when names or ordering change.

Own the connection alongside the view or binding. Use a scoped connection when appropriate. Disconnect before destroying callback targets, and guard or cancel already queued callbacks separately. Avoid ownership cycles. Marshal external updates onto the UI's serial execution context before touching components.

## Publish coherent changes

Distinguish three kinds of delivery.

- Deliver meaningful events in order, including repeated identical messages and rejected actions that leave state unchanged.
- Notify state observers when the value they observe changes. Compare all fields relevant to those observers.
- Coalesce redundant requests to paint the resulting state.

When one update affects several values, install them all before invoking observers. A move that spends the last action point must expose the new position and remaining points together. Prefer one coherent snapshot where convenient. With separate observable values, use this application-side pattern in pseudocode.

```text
next = derive(current, update)
changed = replace_all_without_notifying(next)
reconcile_interaction(next)
notify_changed_values(changed)
deliver_outcome(update)
```

Here the application supplies the operations. Preserve the application's delivery contract and avoid delivering an outcome twice if its update callback already carries it. Queue reentrant updates if they could interrupt a batch. Immutable snapshots help when observers need the previous state. A persistent event history is optional.

## Let Munin present the result

Update existing controls through their setters. Rebuild a subtree when its structure changes. Preserve focus, input and scroll position across ordinary refreshes.

For custom drawing, respect the allocated bounds and requested region, including tiny or empty areas. Invalidate affected regions with `on_redraw` and signal `on_preferred_size_changed` when the preferred size changes. Account for old content when text shrinks. Keep drawing free of model mutations and terminal I/O.

Let the window or host coordinate layout, cursor updates and terminal output. Where scheduling is available, accumulate invalidations and schedule one pending repaint per window. Clear the pending flag before painting so a fresh invalidation can schedule the next frame. Ensure queued work is safe after page replacement or disconnection.

## Verify the behaviour

Choose tests that exercise the change using the application's existing harness.

- Submit once by keyboard and by click where supported. Verify ordinary editing, focus traversal and unhandled input still work.
- Open a page after data arrives, then change the model without pressing a key. Check that unrelated changes preserve a draft or selection and a disappearing target is handled.
- Observe related fields from the first callback. Verify they already agree. Deliver two identical outcomes and check both survive a coalesced repaint.
- Shrink and expand the terminal. Check clipping, stale cells, scrolling, focus and cursor placement.
- Replace or close a page with work pending. Verify no stale callbacks or duplicate subscriptions remain.

Report which behaviours were checked and any missing runtime coverage.
