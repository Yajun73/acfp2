<?php
	require_once("../php_python.php"); 
	$opt = $_GET['opt'];

	switch ($opt)
	{
		case "btn_get_itla_reg":
			$itla_reg_p1 	= $_GET['itla_reg_p1'];
			$ret = ppython("itla::btn_get_itla_reg", $itla_reg_p1);
			echo $ret;
		  	break;
		case "btn_set_itla_reg":
			$itla_reg_p1 	= $_GET['itla_reg_p1'];
			$itla_reg_p2 	= $_GET['itla_reg_p2'];
			$ret = ppython("itla::btn_set_itla_reg", $itla_reg_p1, $itla_reg_p2);
			echo $ret;
			  break;

		case "btn_get_itla_current_values":
			$ret = ppython("itla::btn_get_itla_current_values_byMSAReg");
			// $ret = ppython("itla::btn_get_itla_current_values");
			echo $ret;
		  	break;		
		case "btn_set_itla_status":
			$itla_status 	= $_GET['itla_status'];
			$ret = ppython("itla::btn_set_itla_status", $itla_status);
			echo $ret;
			break;

		case "btn_get_itla_status":
			$ret = ppython("itla::btn_get_itla_status");
			echo $ret;
		  	break;		
			
		/* Main Control settings */
		case "btn_get_itla_settings_freq":
			$ret = ppython("itla::btn_get_itla_settings_freq");
			echo $ret;
			  break;
		case "btn_set_itla_settings_freq":
			$itla_settings_freq 	= $_GET['itla_settings_freq'];
			$ret = ppython("itla::btn_set_itla_settings_freq", $itla_settings_freq);
			echo $ret;
			break;			  

		case "btn_get_itla_settings_grid":
			$ret = ppython("itla::btn_get_itla_settings_grid");
			echo $ret;
			  break;
		case "btn_set_itla_settings_grid":
			$itla_settings_grid 	= $_GET['itla_settings_grid'];
			$ret = ppython("itla::btn_set_itla_settings_grid", $itla_settings_grid);
			echo $ret;
			break;					

		case "btn_get_itla_settings_channel":
			$ret = ppython("itla::btn_get_itla_settings_channel_byMSAReg");
			echo $ret;
			  break;
		case "btn_set_itla_settings_channel":
			$itla_settings_channel 	= $_GET['itla_settings_channel'];
			$ret = ppython("itla::btn_set_itla_settings_channel_byMSAReg", $itla_settings_channel);

			// $ret = ppython("itla::btn_set_itla_settings_channel", $itla_settings_channel);
			echo $ret;
			break;		
			
		case "btn_get_itla_settings_fine_tune":
			$ret = ppython("itla::btn_get_itla_settings_fine_tune_byMSAReg");
			// $ret = ppython("itla::btn_get_itla_settings_fine_tune");
			echo $ret;
			  break;
		case "btn_set_itla_settings_fine_tune":
			$itla_settings_fine_tune 	= $_GET['itla_settings_fine_tune'];
			$ret = ppython("itla::btn_set_itla_settings_fine_tune_byMSAReg", $itla_settings_fine_tune);
			echo $ret;
			break;	


		case "btn_set_laser_settings_freq":
			$laser_settings_freq 	= $_GET['laser_settings_freq'];
			$ret = ppython("itla::btn_set_laser_settings_freq", $laser_settings_freq);
			echo $ret;
			break;	


		case "btn_get_itla_settings_power":
			$ret = ppython("itla::btn_get_itla_settings_power");
			echo $ret;
			  break;
		case "btn_set_itla_settings_power":
			$itla_settings_power 	= $_GET['itla_settings_power'];
			$ret = ppython("itla::btn_set_itla_settings_power", $itla_settings_power);
			echo $ret;
			break;
								
		case "btn_set_cw_mode":
			$ret = ppython("itla::btn_set_cw_mode");
			echo $ret;
			break;
		case "btn_set_normal_mode":			
			$ret = ppython("itla::btn_set_normal_mode");
			echo $ret;
			break;

		case "btn_set_itla_settings_grid":
			$itla_settings_grid 	= $_GET['itla_settings_grid'];
			$ret = ppython("itla::btn_set_itla_settings_grid", $itla_settings_grid);
			echo $ret;
			break;

		default:
			echo "null";
	}

?>