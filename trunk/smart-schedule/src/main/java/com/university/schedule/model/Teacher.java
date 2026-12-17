package com.university.schedule.model;

import java.util.HashMap;
import java.util.List;
import java.util.Map;

public class Teacher {
    private String id;
    private String fullName;
    private boolean allowWindows;
    private Map<Integer, List<Integer>> availableSlots = new HashMap<>();

    public Teacher() {}

    public Teacher(String id, String fullName, boolean allowWindows, Map<Integer, List<Integer>> availableSlots) {
        this.id = id;
        this.fullName = fullName;
        this.allowWindows = allowWindows;
        if (availableSlots != null) this.availableSlots = availableSlots;
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }
    public String getFullName() { return fullName; }
    public void setFullName(String fullName) { this.fullName = fullName; }
    public boolean isAllowWindows() { return allowWindows; }
    public void setAllowWindows(boolean allowWindows) { this.allowWindows = allowWindows; }
    public Map<Integer, List<Integer>> getAvailableSlots() { return availableSlots; }
    public void setAvailableSlots(Map<Integer, List<Integer>> availableSlots) { this.availableSlots = availableSlots; }
}
