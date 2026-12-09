package com.university.schedule.logic;

import com.university.schedule.model.*;
import java.util.*;

public class ScheduleGenerator {

    private final ScheduleValidator validator = new ScheduleValidator();

    private static class PlacementUnit {
        final List<Subject> subjects;
        final WeekType weekType;

        PlacementUnit(List<Subject> subjects, WeekType weekType) {
            this.subjects = subjects;
            this.weekType = weekType;
        }
    }

    private static class SearchContext {
        final List<PlacementUnit> units;
        final ScheduleContext ctx;
        final GlobalSettings settings;
        final long deadline;

        SearchContext(List<PlacementUnit> units, ScheduleContext ctx, GlobalSettings settings, long deadline) {
            this.units = units;
            this.ctx = ctx;
            this.settings = settings;
            this.deadline = deadline;
        }
    }

    public boolean autoGenerate(ScheduleContext ctx, GlobalSettings settings) {
        ctx.getLessons().removeIf(l -> !l.isPinned());

        Map<String, Integer> alreadyPlacedSlots = countPinnedSlots(ctx.getLessons());
        List<PlacementUnit> unitsToPlace = buildPlacementUnits(ctx.getSubjects(), alreadyPlacedSlots);

        SearchContext search = new SearchContext(unitsToPlace, ctx, settings, System.currentTimeMillis() + 12_000);
        boolean success = backtrack(search, 0);

        int pinnedTotal = alreadyPlacedSlots.values().stream().mapToInt(Integer::intValue).sum();
        ctx.addLog("Автосоставление", success
                ? "Расписание успешно сгенерировано (закреплённых пар сохранено: " + pinnedTotal + ")"
                : "Автосоставление завершилось с неразмещёнными парами (проверьте ограничения)");
        return success;
    }

    private Map<String, Integer> countPinnedSlots(List<Lesson> lessons) {
        Map<String, Integer> alreadyPlacedSlots = new HashMap<>();
        for (Lesson pinned : lessons) {
            alreadyPlacedSlots.merge(pinned.getSubjectId(), 1, Integer::sum);
        }
        return alreadyPlacedSlots;
    }

    private List<PlacementUnit> buildPlacementUnits(List<Subject> subjects, Map<String, Integer> alreadyPlacedSlots) {
        Map<String, List<Subject>> streamGroups = new LinkedHashMap<>();
        List<Subject> singleSubjects = new ArrayList<>();

        for (Subject s : subjects) {
            if (s.getStreamId() != null && !s.getStreamId().isBlank()) {
                streamGroups.computeIfAbsent(s.getStreamId().trim(), k -> new ArrayList<>()).add(s);
            } else {
                singleSubjects.add(s);
            }
        }

        List<PlacementUnit> unitsToPlace = new ArrayList<>();
        addStreamUnits(unitsToPlace, streamGroups, alreadyPlacedSlots);
        addSingleUnits(unitsToPlace, singleSubjects, alreadyPlacedSlots);
        return unitsToPlace;
    }

    private void addStreamUnits(List<PlacementUnit> unitsToPlace, Map<String, List<Subject>> streamGroups, Map<String, Integer> alreadyPlacedSlots) {
        for (List<Subject> groupList : streamGroups.values()) {
            Subject sample = groupList.get(0);
            int totalSlotsNeeded = calcSlotsNeeded(sample);
            int minAlreadyPlaced = groupList.stream()
                    .mapToInt(s -> alreadyPlacedSlots.getOrDefault(s.getId(), 0))
                    .min().orElse(0);
            int remaining = Math.max(0, totalSlotsNeeded - minAlreadyPlaced);
            WeekType wt = sample.getPreferredWeekType() != null ? sample.getPreferredWeekType() : WeekType.BOTH;
            for (int i = 0; i < remaining; i++) {
                unitsToPlace.add(new PlacementUnit(groupList, wt));
            }
        }
    }

    private void addSingleUnits(List<PlacementUnit> unitsToPlace, List<Subject> singleSubjects, Map<String, Integer> alreadyPlacedSlots) {
        for (Subject s : singleSubjects) {
            int totalSlotsNeeded = calcSlotsNeeded(s);
            int already = alreadyPlacedSlots.getOrDefault(s.getId(), 0);
            int remaining = Math.max(0, totalSlotsNeeded - already);
            WeekType wt = s.getPreferredWeekType() != null ? s.getPreferredWeekType() : WeekType.BOTH;
            for (int i = 0; i < remaining; i++) {
                unitsToPlace.add(new PlacementUnit(List.of(s), wt));
            }
        }
    }

    private int calcSlotsNeeded(Subject s) {
        int weeks = Math.max(1, s.getEndWeek() - s.getStartWeek() + 1);
        WeekType wt = s.getPreferredWeekType() != null ? s.getPreferredWeekType() : WeekType.BOTH;
        int lessonsPerCycle = (wt == WeekType.BOTH) ? weeks : Math.max(1, (weeks + 1) / 2);
        return Math.max(1, (int) Math.ceil((double) s.getTotalLessons() / lessonsPerCycle));
    }

    private boolean backtrack(SearchContext search, int idx) {
        if (System.currentTimeMillis() > search.deadline) return false;
        if (idx == search.units.size()) return true;

        int maxDays = search.settings.isSaturdayEnabled() ? 6 : 5;
        for (int day = 1; day <= maxDays; day++) {
            for (int num = 1; num <= search.settings.getMaxLessonsPerDay(); num++) {
                if (tryPlaceInSlot(search, idx, day, num)) {
                    return true;
                }
            }
        }
        return false;
    }

    private boolean tryPlaceInSlot(SearchContext search, int idx, int day, int num) {
        PlacementUnit unit = search.units.get(idx);
        for (Room room : search.settings.getRooms()) {
            List<Lesson> batch = createLessonBatch(unit, room.getId(), day, num);
            search.ctx.getLessons().addAll(batch);
            if (validator.validateWithoutWindows(search.ctx, search.settings).isEmpty()
                    && backtrack(search, idx + 1)) {
                return true;
            }
            search.ctx.getLessons().removeAll(batch);
        }
        return false;
    }

    private List<Lesson> createLessonBatch(PlacementUnit unit, String roomId, int day, int num) {
        List<Lesson> batch = new ArrayList<>();
        for (Subject s : unit.subjects) {
            batch.add(new Lesson(
                    UUID.randomUUID().toString(),
                    s.getId(),
                    roomId,
                    day,
                    num,
                    unit.weekType,
                    false
            ));
        }
        return batch;
    }
}
