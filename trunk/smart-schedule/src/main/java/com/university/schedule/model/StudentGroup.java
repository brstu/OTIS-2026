package com.university.schedule.model;

import java.util.ArrayList;
import java.util.List;

public class StudentGroup {
    private static final String DEFAULT_FACULTY = "Факультет электронно-информационных систем (ФЭИС)";
    private static final String DEFAULT_SPECIALTY = "Общая специальность";

    private String id;
    private String name;
    private String faculty = DEFAULT_FACULTY;
    private int course = 1;
    private String specialty = "Программное обеспечение информационных технологий";
    private int totalStudents;
    private boolean allowWindows;
    private List<Subgroup> subgroups = new ArrayList<>();

    public StudentGroup() {
        // Пустой конструктор необходим для десериализации Jackson JSON
    }

    public StudentGroup(String id, String name, int totalStudents, boolean allowWindows, List<Subgroup> subgroups) {
        this(id, name, DEFAULT_FACULTY, 1, DEFAULT_SPECIALTY, totalStudents, allowWindows, subgroups);
    }

    public StudentGroup(String id, String name, String faculty, int course, int totalStudents, boolean allowWindows, List<Subgroup> subgroups) {
        this(id, name, faculty, course, DEFAULT_SPECIALTY, totalStudents, allowWindows, subgroups);
    }

    @SuppressWarnings("java:S107")
    public StudentGroup(String id, String name, String faculty, int course, String specialty, int totalStudents, boolean allowWindows, List<Subgroup> subgroups) {
        this.id = id;
        this.name = name;
        this.faculty = (faculty != null && !faculty.isBlank()) ? faculty : DEFAULT_FACULTY;
        this.course = course > 0 ? course : 1;
        this.specialty = (specialty != null && !specialty.isBlank()) ? specialty : DEFAULT_SPECIALTY;
        this.totalStudents = totalStudents;
        this.allowWindows = allowWindows;
        if (subgroups != null) this.subgroups = subgroups;
    }

    public String getId() { return id; }
    public void setId(String id) { this.id = id; }

    public String getName() { return name; }
    public void setName(String name) { this.name = name; }

    public String getFaculty() { return faculty; }
    public void setFaculty(String faculty) { this.faculty = faculty; }

    public int getCourse() { return course; }
    public void setCourse(int course) { this.course = course; }

    public String getSpecialty() { return specialty; }
    public void setSpecialty(String specialty) { this.specialty = specialty; }

    public int getTotalStudents() { return totalStudents; }
    public void setTotalStudents(int totalStudents) { this.totalStudents = totalStudents; }

    public boolean isAllowWindows() { return allowWindows; }
    public void setAllowWindows(boolean allowWindows) { this.allowWindows = allowWindows; }

    public List<Subgroup> getSubgroups() { return subgroups; }
    public void setSubgroups(List<Subgroup> subgroups) { this.subgroups = subgroups; }
}
