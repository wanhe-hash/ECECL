// 入口文件：创建Vue应用并注册ElementPlus组件库
import { createApp } from 'vue'
import ElementPlus from 'element-plus'
import 'element-plus/dist/index.css'
import App from './App.vue'

// 创建应用实例，挂载ElementPlus后挂载到#app节点
const app = createApp(App)
app.use(ElementPlus)
app.mount('#app')
