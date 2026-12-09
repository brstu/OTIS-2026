package com.university.schedule.model;

import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;

public class GlobalSettings {
    private int maxLessonsPerDay = 6;
    private boolean saturdayEnabled = true;
    private Map<Integer, String> bellSchedule = new LinkedHashMap<>();
    private List<Room> rooms = new ArrayList<>();

    public GlobalSettings() {
        bellSchedule.put(1, "08:30 - 10:05");
        bellSchedule.put(2, "10:15 - 11:50");
        bellSchedule.put(3, "12:10 - 13:45");
        bellSchedule.put(4, "13:55 - 15:30");
    }

    public int getMaxLessonsPerDay() { return maxLessonsPerDay; }
    public void setMaxLessonsPerDay(int maxLessonsPerDay) { this.maxLessonsPerDay = maxLessonsPerDay; }
    public boolean isSaturdayEnabled() { return saturdayEnabled; }
    public void setSaturdayEnabled(boolean saturdayEnabled) { this.saturdayEnabled = saturdayEnabled; }
    public Map<Integer, String> getBellSchedule() { return bellSchedule; }
    public void setBellSchedule(Map<Integer, String> bellSchedule) { this.bellSchedule = bellSchedule; }
    public List<Room> getRooms() { return rooms; }
    public void setRooms(List<Room> rooms) { this.rooms = rooms; }
}
