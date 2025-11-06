import { NavLink } from 'react-router-dom';
import {
    Menu,
    ChevronLeft,
    University,
    Compass,
    Users,
    BookOpen,
    GraduationCap,
    UserCog,
    UserCheck
} from 'lucide-react';
import { useLayout } from '../context/LayoutContext';
import '../components-styles/sidebar.css';

export default function Sidebar() {
    const { collapsed, toggleSidebar } = useLayout();

    const menuItems = [
        { to: '/faculties', icon: <University size={20} />, label: 'Факультеты' },
        { to: '/specializations', icon: <Compass size={20} />, label: 'Направления' },
        { to: '/groups', icon: <Users size={20} />, label: 'Группы' },
        { to: '/subjects', icon: <BookOpen size={20} />, label: 'Предметы' },
        { to: '/teachers', icon: <UserCheck size={20} />, label: 'Преподаватели' },
        { to: '/students', icon: <GraduationCap size={20} />, label: 'Студенты' },
        { to: '/admins', icon: <UserCog size={20} />, label: 'Администраторы' }
    ];

    return (
        <aside className={`sidebar ${collapsed ? 'collapsed' : ''}`}>
            <div className="sidebar-top">
                <button className="burger-btn" onClick={toggleSidebar}>
                    {collapsed ? <Menu size={22} /> : <ChevronLeft size={22} />}
                </button>
                {!collapsed && <span className="sidebar-title">Админ-панель</span>}
            </div>

            <nav className="sidebar-menu">
                {menuItems.map(item => (
                    <NavLink
                    key={item.to}
                    to={item.to}
                    end
                    className={({ isActive }) =>
                        `sidebar-item ${isActive ? 'active' : ''}`
                    }
                    title={collapsed ? item.label : ''}
                >
                    <span className="sidebar-icon">{item.icon}</span>
                    {!collapsed && <span className="sidebar-label">{item.label}</span>}
                </NavLink>
                ))}
            </nav>
        </aside>
    );
}
