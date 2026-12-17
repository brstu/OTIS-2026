package com.university.schedule.model;

import java.util.ArrayList;
import java.util.List;

public class ScheduleContext {
    private List<Teacher> teachers = new ArrayList<>();
    private List<StudentGroup> groups = new ArrayList<>();
    private List<Discipline> disciplines = new ArrayList<>();
    private List<Subject> subjects = new ArrayList<>();
    private List<Lesson> lessons = new ArrayList<>();
    private List<AuditLogEntry> logs = new ArrayList<>();

    public ScheduleContext() {
        // Пустой конструктор необходим для десериализации Jackson JSON
    }

    public List<Teacher> getTeachers() { return teachers; }
    public void setTeachers(List<Teacher> teachers) { this.teachers = teachers; }

    public List<StudentGroup> getGroups() { return groups; }
    public void setGroups(List<StudentGroup> groups) { this.groups = groups; }

    public List<Discipline> getDisciplines() { return disciplines; }
    public void setDisciplines(List<Discipline> disciplines) { this.disciplines = disciplines; }

    public List<Subject> getSubjects() { return subjects; }
    public void setSubjects(List<Subject> subjects) { this.subjects = subjects; }

    public List<Lesson> getLessons() { return lessons; }
    public void setLessons(List<Lesson> lessons) { this.lessons = lessons; }

    public List<AuditLogEntry> getLogs() { return logs; }
    public void setLogs(List<AuditLogEntry> logs) { this.logs = logs; }

    public void addLog(String category, String action) {
        if (logs == null) logs = new ArrayList<>();
        logs.add(0, new AuditLogEntry(category, action)); // Новые записи сверху
        if (logs.size() > 500) {
            logs.remove(logs.size() - 1);
        }
    }
}
